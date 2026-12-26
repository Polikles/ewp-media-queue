#include "../gui.hpp"
#include "../queue_access.hpp"
#include "../recycle_bin.hpp"
#include <future>
#include <map>

namespace
{
	using targets_t = std::unordered_set<std::wstring>;
	using manifest = std::map<std::wstring, output_files::list>;

	struct result
	{
		manifest failed;
		std::wstring details;
	};

	result recycle(const manifest &jobs, const std::unordered_set<std::string> &shared)
	{
		result report;
		const auto com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
		std::map<fs::path, std::string> recycled;
		for(const auto &[url, files] : jobs)
			for(const auto &file : files)
			{
				if(auto it = recycled.find(file.path); it != recycled.end() && it->second == file.identity)
					continue;

				const wchar_t *reason = nullptr;
				if(!file.identity.empty() && shared.contains(file.identity))
					reason = l10n::tr(L"Another queue item uses this file");
				else if(!output_files::unchanged(file))
					reason = l10n::tr(L"Missing, changed or inaccessible");
				else if(FAILED(com) || !recycle_bin::move(file))
					reason = l10n::tr(L"Could not confirm a move to the Recycle Bin");
				else
				{
					recycled.emplace(file.path, file.identity);
					continue;
				}
				report.failed[url].push_back(file);
				report.details += file.path.filename().wstring() + L"  -  " + reason + L"\r\n" + file.path.wstring() + L"\r\n\r\n";
			}
		if(SUCCEEDED(com)) CoUninitialize();
		return report;
	}
}

void GUI::confirm_removal(removal scope)
{
	using namespace nana;
	using ::widgets::theme;
	if(g_exiting || removing_items || loading_cached_items || !queue_loaded) return;

	const auto selected = lbq.selected();
	if(scope == removal::group && selected.empty()) return;
	targets_t targets;
	manifest jobs;
	std::unordered_set<std::string> shared;
	std::wstring preview;
	size_t active = 0;
	for(size_t cat = 0; cat < lbq.size_categ(); ++cat)
		for(auto item : lbq.at(cat))
		{
			const auto &url = item.value<lbqval_t>().url;
			auto &job = bottoms.at(url);
			if((scope == removal::selected && !item.selected()) ||
				(scope == removal::group && cat != selected.front().cat) ||
				(scope == removal::completed && item.text(3) != "done"))
			{
				for(const auto &file : job.outputs) shared.insert(file.identity);
				continue;
			}
			targets.insert(url);
			preview += L"#" + to_wstring(item.text(0)) + L"   " + to_wstring(item.text(2)) + L"\r\n";
			if(job.started || job.pending_start || job.info_thread.joinable()) ++active;
			// A running worker can still produce new files. They are outside
			// the list shown for consent and must stay on disk.
			if(job.started)
			{
				for(const auto &file : job.outputs) shared.insert(file.identity);
				continue;
			}
			for(const auto &file : job.outputs)
			{
				preview += L"      " + file.path.filename().wstring() + L"\r\n      " + file.path.wstring() + L"\r\n";
				jobs[url].push_back(file);
			}
		}

	if(targets.empty()) return;
	removing_items = true;
	themed_form fm {nullptr, *this, {}, appear::decorate<appear::sizable>{}};
	fm.center(720, 395);
	const std::string caption = scope == removal::all ? l10n::tr("Clear queue") :
		scope == removal::group ? l10n::tr("Remove this playlist") :
		scope == removal::completed ? l10n::tr("Remove completed items") : l10n::tr("Remove selected items");
	fm.caption(title + " - " + caption);
	fm.snap(conf.cbsnap);
	fm.bgcolor(theme::fmbg);
	fm.div(R"(vert margin=18
		<summary weight=26> <hint weight=25> <weight=9> <items> <weight=13>
		<disk weight=25> <detail weight=25> <weight=12>
		<weight=34 <> <remove weight=168> <weight=10> <cancel weight=110>>
	)");
	::widgets::Label summary {fm, l10n::tr("Remove ") + std::to_string(targets.size()) +
		(targets.size() == 1 ? l10n::tr(" item from the queue?") : l10n::tr(" items from the queue?"))},
		hint {fm, active ? l10n::tr("Active jobs in this list will stop. Partial files and new outputs will stay on disk.") :
			l10n::tr("Review the queue items and their recorded output paths.")},
		detail {fm, jobs.empty() ? l10n::tr("No finished files are recorded for these items.") : l10n::tr("All files will stay on disk.")};
	::widgets::Textbox items {fm};
	::widgets::cbox disk {fm, l10n::tr("Delete files from disk")};
	::widgets::Button remove {fm, l10n::tr("Remove")}, cancel {fm, l10n::tr("Cancel")};
	fm["summary"] << summary;
	fm["hint"] << hint;
	fm["items"] << items;
	fm["disk"] << disk;
	fm["detail"] << detail;
	fm["remove"] << remove;
	fm["cancel"] << cancel;
	for(auto label : {&summary, &hint, &detail})
		label->text_align(align::left, align_v::center);
	items.multi_lines(true);
	items.line_wrapped(true);
	items.padding(5, 6, 5, 6);
	items.editable(false);
	items.caption(preview);
	disk.check(false);
	disk.enabled(!jobs.empty());
	disk.events().checked([&]
	{
		detail.caption(disk.checked() ? l10n::tr("Move listed files to the Windows Recycle Bin. Keep items with file errors.") :
			l10n::tr("All files will stay on disk."));
		remove.caption(disk.checked() ? l10n::tr("Move to Recycle Bin") : l10n::tr("Remove"));
	});

	bool busy = false, dispatched = false;
	std::future<result> work;
	result report;
	timer poll;
	poll.interval(std::chrono::milliseconds {65});
	poll.elapse([&]
	{
		if(work.valid())
		{
			if(work.wait_for(std::chrono::seconds {0}) != std::future_status::ready) return;
			try { report = work.get(); }
			catch(...)
			{
				report.failed = jobs;
				report.details = l10n::tr(L"Could not verify the Recycle Bin operation.\r\n") + preview;
			}
		}

		// Workers can send synchronous UI messages. Wait without blocking
		// the message loop and erase only after they have left the queue.
		std::unique_lock access {queue_access::mutex, std::try_to_lock};
		if(!access.owns_lock()) return;
		for(const auto &url : targets)
			if(!workers_stopped(url)) return;
		if(disk.checked() && !dispatched && !jobs.empty())
		{
			detail.caption(l10n::tr("Moving files to the Recycle Bin..."));
			dispatched = true;
			try
			{
				work = std::async(std::launch::async, recycle, jobs, shared);
				return;
			}
			catch(...)
			{
				report.failed = jobs;
				report.details = l10n::tr(L"Could not start the Recycle Bin operation.\r\n") + preview;
			}
		}

		poll.stop();
		for(auto &[url, files] : report.failed)
		{
			targets.erase(url);
			auto &job = bottoms.at(url);
			job.outputs = std::move(files);
			auto item = lbq.item_from_value(url);
			job.keep_completed = item.text(3) == "done";
			queue_save_item(job, {item.text(1), item.text(2), item.text(3), item.text(4),
				item.text(5), item.text(6), item.text(7), item.text(8)}, true);
			if(job.keep_completed && !queue_store().clear_done(to_utf8(url))) queue_write_failed = true;
		}
		erase_rows(targets);
		access.unlock();
		busy = false;
		if(report.failed.empty()) fm.close();
		else
		{
			summary.caption(l10n::tr("Kept ") + std::to_string(report.failed.size()) +
				(report.failed.size() == 1 ? l10n::tr(" item in the queue.") : l10n::tr(" items in the queue.")));
			hint.caption(l10n::tr("Check these files and try again, or remove the entries without deleting files."));
			items.caption(report.details);
			detail.caption(l10n::tr("Files already moved can be restored from the Recycle Bin."));
			disk.hide();
			remove.hide();
			cancel.caption(l10n::tr("Close"));
			cancel.enabled(true);
			cancel.focus();
		}
	});
	remove.events().click([&]
	{
		busy = true;
		disk.enabled(false);
		remove.enabled(false);
		cancel.enabled(false);
		detail.caption(l10n::tr("Waiting for active jobs to stop..."));
		for(const auto &url : targets)
		{
			auto &job = bottoms.at(url);
			job.pending_start = false;
			job.working_info = false;
			job.working = false;
		}
		poll.start();
	});
	cancel.events().click([&] { fm.close(); });
	fm.events().unload([&](const arg_unload &arg) { arg.cancel = busy; });
	fm.theme_callback([&](bool)
	{
		fm.bgcolor(theme::fmbg);
		fm.refresh_widgets();
		return false;
	});
	if(conf.cbtheme == 2) fm.system_theme(true);
	else fm.dark_theme(conf.cbtheme == 0);
	api::track_window_size(fm, fm.size(), false);
	fm.collocate();
	cancel.focus();
	fm.modality();
	removing_items = false;
}
