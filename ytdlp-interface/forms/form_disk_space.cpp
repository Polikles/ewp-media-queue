#include "../gui.hpp"
#include <future>


namespace
{
	using namespace disk_space;

	destination probe_folder(const std::wstring &path)
	{
		std::error_code error;
		auto folder = fs::canonical(path, error);
		if(error || !fs::is_directory(folder, error))
			return {l10n::tr(L"missing:") + path, path, {}};

		std::wstring root(32768, L'\0');
		if(!GetVolumePathNameW(folder.c_str(), root.data(), static_cast<DWORD>(root.size())))
			return {l10n::tr(L"unresolved:") + path, path, {}};
		root.resize(wcslen(root.c_str()));

		// A volume mounted at multiple local paths has one pool of free space.
		// SMB shares can provide a root but no local volume GUID.
		wchar_t guid[64] {};
		auto key = GetVolumeNameForVolumeMountPointW(root.c_str(), guid, 64) ? std::wstring(guid) : root;
		CharUpperBuffW(key.data(), static_cast<DWORD>(key.size()));
		ULARGE_INTEGER free {};
		folder /= L"";
		if(!GetDiskFreeSpaceExW(folder.c_str(), &free, nullptr, nullptr))
			return {key, root, {}};
		return {key, root, free.QuadPart};
	}

	std::future<report> check_folders(std::vector<job> rows, size_t limit)
	{
		// Disconnected shares can take time to respond. Keep the work independent
		// of the GUI so closing the dialog never waits for a filesystem call.
		std::packaged_task<report()> work {[rows = std::move(rows), limit]
		{
			SetThreadErrorMode(SEM_FAILCRITICALERRORS, nullptr);
			return summarize(rows, limit, probe_folder);
		}};
		auto future = work.get_future();
		std::thread(std::move(work)).detach();
		return future;
	}

	std::string short_folder(const std::wstring &path)
	{
		if(path.size() <= 32) return nana::to_utf8(path);
		const fs::path folder {path};
		auto name = folder.filename();
		if(name.empty()) name = folder.parent_path().filename();
		return nana::to_utf8((folder.root_path() / L"..." / name).wstring());
	}

	std::string quantity(bytes size)
	{
		return size < 1024 ? std::to_string(size) + " B" : util::int_to_filesize(size, false);
	}

	std::string planned(amount size, bool partial = false)
	{
		if(!size || (!*size && partial)) return "?";
		return (*size ? "~" : "") + quantity(*size) + (partial ? " + ?" : "");
	}

	std::string assessment(const volume &v)
	{
		if(!v.disk.available) return l10n::tr("Unavailable");
		if(v.overflow) return l10n::tr("Over limit");
		if(!*v.disk.available) return l10n::tr("Disk full");
		if(v.warning()) return quantity(v.required - *v.disk.available) + l10n::tr(" short");
		return v.partial ? l10n::tr("Partial") : l10n::tr("Fits estimate");
	}

	bool warning(const report &data)
	{
		return std::any_of(data.begin(), data.end(), [](const auto &v) { return v.warning(); });
	}
}


bool GUI::check_disk_space(const std::unordered_set<std::wstring> &targets)
{
	using namespace nana;
	using ::widgets::theme;
	const bool before_start = !targets.empty();
	if(g_exiting || removing_items || loading_cached_items) return false;

	auto inspect = [&]
	{
		std::vector<disk_space::job> rows;
		for(size_t cat = 0; cat < lbq.size_categ(); ++cat)
			for(auto item : lbq.at(cat))
			{
				const auto &url = item.value<lbqval_t>().url;
				if(!bottoms.contains(url) || item.checked() || item.text(3) == "done" || item.text(3) == "skip")
					continue;
				const auto &job = bottoms.at(url);
				const bool requested = !before_start || targets.contains(url);
				if(!requested && !job.started && !job.pending_start) continue;
				const auto folder = (appdir / job.outpath).lexically_normal();
				rows.push_back({item.text(0), item.text(2), folder.wstring(), job.storage_estimate(), requested});
			}
		return check_folders(std::move(rows), conf.cb_lengthyproc ? 0u : std::max(1u, conf.max_concurrent_downloads));
	};

	auto task = inspect();
	std::optional<disk_space::report> initial;
	if(before_start && task.wait_for(std::chrono::milliseconds {75}) == std::future_status::ready)
	{
		try { initial = task.get(); }
		catch(const std::exception &) {}
		if(initial && !warning(*initial)) return !initial->empty();
	}

	bool approved = false;
	themed_form fm {nullptr, *this, {}, appear::decorate<appear::minimize, appear::sizable>{}};
	fm.center(875, 496);
	fm.caption(title + l10n::tr(" - Disk space"));
	fm.snap(conf.cbsnap);
	fm.bgcolor(theme::fmbg);
	fm.div(R"(vert margin=18
		<summary weight=26> <weight=7> <drives weight=119> <weight=12>
		<scope weight=23> <weight=6> <files> <weight=6>
		<weight=25 <path_label weight=80> <full_path>> <weight=7>
		<help weight=24> <detail weight=24> <weight=13>
		<weight=34 <refresh weight=112> <> <proceed weight=154> <weight=10> <cancel weight=111>>
	)");

	::widgets::Label summary {fm, l10n::tr("Checking destination folders...")},
		scope {fm, before_start ? l10n::tr("Requested jobs and active or waiting jobs on the same volumes") :
			l10n::tr("Queue items by volume, excluding completed and skipped jobs")},
		help {fm, l10n::tr("Needed includes output and temporary files. A question mark means some sizes are unknown.")},
		detail {fm, conf.cb_lengthyproc ? l10n::tr("Temporary space allows for overlapping conversions and merges.") :
			l10n::tr("Temporary space accounts for the configured number of simultaneous downloads.")};
	::widgets::Listbox drives {fm}, files {fm};
	::widgets::Label path_label {fm, "Folder"};
	::widgets::Textbox folder_path {fm};
	folder_path.multi_lines(false);
	folder_path.editable(false);
	folder_path.padding(3, 5, 0, 5);
	files.enable_single(true, false);
	files.events().selected([&](const arg_listbox &arg)
	{
		if(arg.item.selected())
			folder_path.caption(arg.item.value<std::wstring>());
	});
	::widgets::Button refresh {fm, l10n::tr("Refresh")}, proceed {fm, l10n::tr("Start anyway")}, cancel {fm, before_start ? l10n::tr("Cancel") : l10n::tr("Close")};
	fm["summary"] << summary;
	fm["drives"] << drives;
	fm["scope"] << scope;
	fm["files"] << files;
	fm["path_label"] << path_label;
	fm["full_path"] << folder_path;
	fm["help"] << help;
	fm["detail"] << detail;
	fm["refresh"] << refresh;
	fm["proceed"] << proceed;
	fm["cancel"] << cancel;
	fm.get_place().field_display("proceed", before_start);
	for(auto label : {&summary, &scope, &help, &detail, &path_label})
		label->text_align(align::left, align_v::center);
	for(auto table : {&drives, &files})
	{
		table->sortable(false);
		table->column_movable(false);
		table->scheme().item_height_ex = 8;
	}
	drives.append_header(l10n::tr("Volume"), dpi_scale(116));
	drives.append_header(l10n::tr("Jobs"), dpi_scale(49));
	drives.append_header(l10n::tr("Output"), dpi_scale(131));
	drives.append_header(l10n::tr("Temporary"), dpi_scale(131));
	drives.append_header(l10n::tr("Needed"), dpi_scale(135));
	drives.append_header(l10n::tr("Free"), dpi_scale(108));
	drives.append_header(l10n::tr("Status"), dpi_scale(137));
	files.append_header("#", dpi_scale(46));
	files.append_header(l10n::tr("Media title"), dpi_scale(231));
	files.append_header(l10n::tr("Output"), dpi_scale(131));
	files.append_header(l10n::tr("Temporary"), dpi_scale(131));
	files.append_header(l10n::tr("Destination"), dpi_scale(275));
	files.events().resized([&]
	{
		const auto fixed = dpi_scale(46 + 231 + 131 + 131 + 30);
		if(files.size().width > fixed)
			files.column_at(4).width(files.size().width - fixed);
	});

	refresh.enabled(false);
	proceed.enabled(false);
	timer poll;
	bool first = true;
	poll.interval(std::chrono::milliseconds {80});
	poll.elapse([&]
	{
		if(!initial && (!task.valid() || task.wait_for(std::chrono::seconds {0}) != std::future_status::ready)) return;
		poll.stop();
		refresh.enabled(true);
		disk_space::report data;
		try
		{
			data = initial ? std::move(*initial) : task.get();
			initial.reset();
		}
		catch(const std::exception &)
		{
			summary.caption(l10n::tr("Could not check the destinations. Refresh to try again."));
			return;
		}
		const bool alert = warning(data);
		if(first && before_start && !alert && !data.empty())
		{
			approved = true;
			fm.close();
			return;
		}
		first = false;
		size_t partial = 0;
		bool any_known = false;
		drives.auto_draw(false);
		files.auto_draw(false);
		for(const auto &v : data)
		{
			partial += v.partial;
			any_known |= v.required != 0;
			drives.at(0).append({short_folder(v.disk.label), std::to_string(v.jobs.size()),
				planned(v.output, v.unknown_output), planned(v.temporary, v.unknown_temp),
				planned(v.required, v.partial != 0), v.disk.available ? quantity(*v.disk.available) : "?", assessment(v)});
			for(const auto &row : v.jobs)
			{
				files.at(0).append({row.number, row.title, planned(row.size.output, row.size.extras),
					planned(row.size.temporary), short_folder(row.folder)});
				files.at(0).back().value(row.folder);
			}
		}
		drives.auto_draw(true);
		files.auto_draw(true);
		if(files.at(0).size()) files.at(0).at(0).select(true);
		if(data.empty()) summary.caption(l10n::tr("No unfinished jobs to check."));
		else if(alert) summary.caption(l10n::tr("Low space or unavailable destination. Check the folders before starting."));
		else if(!any_known) summary.caption(l10n::tr("Size estimates are unavailable. Check free space before starting."));
		else if(partial) summary.caption(l10n::tr("Known sizes fit. Incomplete estimates for ") + std::to_string(partial) +
			(partial == 1 ? l10n::tr(" item.") : l10n::tr(" items.")));
		else summary.caption(l10n::tr("Estimated output and temporary files fit on all listed volumes."));
		proceed.caption(alert ? l10n::tr("Start anyway") : l10n::tr("Start"));
		proceed.enabled(before_start && !data.empty());
	});
	refresh.events().click([&]
	{
		if(removing_items || g_exiting) return;
		refresh.enabled(false);
		proceed.enabled(false);
		drives.clear();
		files.clear();
		folder_path.caption("");
		summary.caption(l10n::tr("Checking destination folders..."));
		task = inspect();
		poll.start();
	});
	cancel.events().click([&] { fm.close(); });
	proceed.events().click([&] { approved = true; fm.close(); });
	fm.events().unload([&] { poll.stop(); });
	fm.theme_callback([&](bool)
	{
		fm.bgcolor(theme::fmbg);
		fm.refresh_widgets();
		drives.refresh_theme();
		files.refresh_theme();
		return false;
	});
	if(conf.cbtheme == 2) fm.system_theme(true);
	else fm.dark_theme(conf.cbtheme == 0);
	api::track_window_size(fm, fm.size(), false);
	fm.collocate();
	cancel.focus();
	poll.start();
	fm.modality();
	return approved && !g_exiting && !removing_items;
}
