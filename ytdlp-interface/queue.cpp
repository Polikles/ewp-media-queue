#include "gui.hpp"
#include "queue_access.hpp"
#include "queue_export.hpp"
#include "queue_backup.hpp"
#include "intake.hpp"
#include <commdlg.h>
#include <codecvt>
#include <limits>
#include <nana/gui/filebox.hpp>


namespace
{
	// Write beside the chosen file so a failed write cannot truncate a
	// previous batch. The common dialog handles overwrite confirmation.
	void export_links(HWND owner, const std::vector<queue_export::row> &rows, queue_export::scope which)
	{
		const auto data = queue_export::batch(rows, which);
		auto error = [owner](const wchar_t *message)
		{
			MessageBoxW(owner, message, l10n::tr(L"Export links to TXT"), MB_ICONWARNING | MB_OK);
		};
		if(!data) return error(l10n::tr(L"A queue entry contains an invalid URL. No file was written."));
		if(data->empty()) return error(l10n::tr(L"No links match this export."));
		wchar_t path[32768] {L"queue.txt"};
		OPENFILENAMEW dialog {sizeof(dialog)};
		dialog.hwndOwner = owner;
		dialog.lpstrTitle = l10n::tr(L"Export private links for yt-dlp (URLs only)");
		dialog.lpstrFile = path;
		dialog.nMaxFile = static_cast<DWORD>(std::size(path));
		dialog.lpstrFilter = l10n::tr(L"Text files (*.txt)\0*.txt\0");
		dialog.lpstrDefExt = L"txt";
		dialog.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_DONTADDTORECENT;
		if(!GetSaveFileNameW(&dialog))
		{
			if(CommDlgExtendedError()) error(l10n::tr(L"Could not open the save dialog."));
			return;
		}
		const fs::path file = path;
		if(_wcsicmp(file.extension().c_str(), L".txt"))
			return error(l10n::tr(L"Choose a filename ending in .txt."));
		wchar_t temp[MAX_PATH] {};
		if(!GetTempFileNameW(file.parent_path().c_str(), L"ytq", 0, temp))
			return error(l10n::tr(L"Cannot create a temporary file in this folder."));
		std::ofstream out {fs::path(temp), std::ios::binary};
		out << *data;
		out.close();
		if(!out || !MoveFileExW(temp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
		{
			DeleteFileW(temp);
			error(l10n::tr(L"Could not save the list. Check folder permissions and available space."));
		}
	}

	bool show_in_explorer(const output_files::list &files)
	{
		std::map<fs::path, std::vector<fs::path>> folders;
		for(const auto &file : files)
			if(output_files::unchanged(file))
				folders[file.path.parent_path()].push_back(file.path);

		bool ok = !folders.empty();
		for(const auto &[folder, paths] : folders)
		{
			auto parent = ILCreateFromPathW(folder.c_str());
			std::vector<PIDLIST_ABSOLUTE> items;
			std::vector<PCUITEMID_CHILD> children;
			for(const auto &path : paths)
				if(auto id = ILCreateFromPathW(path.c_str()))
				{
					items.push_back(id);
					children.push_back(ILFindLastID(id));
				}

			if(!parent || children.empty() || FAILED(SHOpenFolderAndSelectItems(parent,
				static_cast<UINT>(children.size()), children.data(), 0)) || children.size() != paths.size())
				ok = false;
			for(auto id : items) ILFree(id);
			ILFree(parent);
		}
		return ok;
	}
}

void GUI::backup_queue(bool importing)
{
	using namespace nana;
	using namespace queue_backup;
	const wchar_t *title = importing ? l10n::tr(L"Import queue backup") : l10n::tr(L"Export queue backup");
	auto error = [&](const wchar_t *reason) { MessageBoxW(hwnd, reason, title, MB_ICONWARNING | MB_OK); };
	auto idle = [&]
	{
		if(!queue_loaded || g_exiting || total_info_threads || loading_cached_items || removing_items ||
			adding_links || engine_install.valid()) return false;
		for(auto &[key, job] : bottoms)
			if(job->started || job->pending_start || job->info_thread.joinable()) return false;
		return true;
	};
	if(!idle()) return error(l10n::tr(L"Stop the queue and wait for inspections to finish first."));
	auto valid_url = [](const std::string &url) { return intake::valid_url(nana::to_wstring(url)); };
	wchar_t path[32768] {};
	if(!importing) wcscpy_s(path, L"queue.ewpq");
	OPENFILENAMEW dialog {sizeof(dialog)};
	dialog.hwndOwner = hwnd;
	dialog.lpstrTitle = importing ? l10n::tr(L"Import a trusted queue backup") : l10n::tr(L"Save private queue backup (links and destinations)");
	dialog.lpstrFile = path;
	dialog.nMaxFile = static_cast<DWORD>(std::size(path));
	dialog.lpstrFilter = l10n::tr(L"EwP queue backup (*.ewpq)\0*.ewpq\0");
	dialog.lpstrDefExt = L"ewpq";
	dialog.Flags = OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_DONTADDTORECENT |
		(importing ? OFN_FILEMUSTEXIST : OFN_OVERWRITEPROMPT);
	if(!(importing ? GetOpenFileNameW(&dialog) : GetSaveFileNameW(&dialog)))
	{
		if(CommDlgExtendedError()) error(l10n::tr(L"Could not open the file dialog."));
		return;
	}
	if(!idle()) return error(l10n::tr(L"The queue changed. Wait for it to become idle and try again."));
	const fs::path file = path;
	if(_wcsicmp(file.extension().c_str(), L".ewpq")) return error(l10n::tr(L"Choose a filename ending in .ewpq."));
	try
	{
		auto root = queue_backup::create();
		bool custom = false;
		if(!importing)
		{
			for(size_t cat = 0; cat < lbq.size_categ(); ++cat)
				for(auto row : lbq.at(cat))
				{
					const auto &url = row.value<lbqval_t>().url;
					auto &job = bottoms.at(url);
					nlohmann::json cache;
					job.to_json(cache, false);
					auto options = choices(cache);
					// A relative path was relative to the old portable installation.
					options["outpath"] = to_utf8((appdir / job.outpath).lexically_normal().wstring());
					if(!job.outfile.empty())
						options["outfile"] = to_utf8((appdir / job.outpath / job.outfile.filename()).lexically_normal().wstring());
					// Make inherited track selections explicit for another installation.
					options["sub_langs"] = job.match_audio_language() ? gui_bottom::match_audio : job.subtitle_languages();
					options["sub_format"] = job.sub_format.empty() ? conf.sub_format : job.sub_format;
					custom |= options.contains("custom_arguments");
					root["items"].push_back({{"url", to_utf8(url)}, {"title", row.text(2)}, {"format", row.text(7)},
						{"status", row.checked() ? "skip" : queue_backup::status(row.text(3))},
						{"size", row.text(8)}, {"options", std::move(options)}});
				}
			if(custom)
			{
				auto answer = MessageBoxW(hwnd, l10n::tr(L"Include custom arguments? They may contain private credentials. "
					L"They will be disabled on import until you review them."), title, MB_YESNOCANCEL | MB_DEFBUTTON2 | MB_ICONWARNING);
				if(answer != IDYES && answer != IDNO) return;
				if(answer == IDNO) for(auto &row : root["items"]) row["options"].erase("custom_arguments");
			}
			validate(root, valid_url);
			const auto serialized = root.dump(2);
			if(serialized.size() > max_bytes) return error(l10n::tr(L"The queue backup exceeds 32 MiB."));
			wchar_t temporary[MAX_PATH] {};
			if(!GetTempFileNameW(file.parent_path().c_str(), L"ewp", 0, temporary))
				return error(l10n::tr(L"Cannot create a temporary file in this folder."));
			std::ofstream out {fs::path(temporary), std::ios::binary};
			out << serialized;
			out.close();
			if(!out || !MoveFileExW(temporary, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
			{
				DeleteFileW(temporary);
				error(l10n::tr(L"Could not save the queue backup. Check permissions and available space."));
			}
			return;
		}

		const auto length = fs::file_size(file);
		if(length > max_bytes) return error(l10n::tr(L"This file exceeds 32 MiB."));
		std::string raw(size_t(length), '\0');
		std::ifstream in {file, std::ios::binary};
		if(!in.read(raw.data(), raw.size()) || in.peek() != EOF) return error(l10n::tr(L"Could not read the backup."));
		root = nlohmann::json::parse(raw, [](int depth, auto, auto &) { require(depth <= 12); return true; });
		validate(root, valid_url);
		std::vector<std::pair<std::wstring, nlohmann::json>> jobs;
		size_t inspect {};
		for(const auto &row : root.at("items"))
		{
			auto url = to_wstring(row.at("url").get<std::string>());
			if(bottoms.contains(url)) continue;
			auto data = recovery(row);
			const fs::path directory = to_wstring(data.at("outpath").get<std::string>());
			require(directory.is_absolute());
			if(data.contains("outfile"))
			{
				const fs::path custom = to_wstring(data.at("outfile").get<std::string>());
				require(custom.has_filename() && custom == directory / custom.filename());
			}
			if(data.contains("pending_inspection")) ++inspect;
			custom |= !data.at("com_args").get_ref<const std::string &>().empty();
			jobs.emplace_back(std::move(url), std::move(data));
		}
		if(jobs.empty()) return error(l10n::tr(L"All the links in this backup are already in your queue."));
		auto message = l10n::tr(L"Append ") + std::to_wstring(jobs.size()) + l10n::tr(L" items and keep the current queue? ") +
			std::to_wstring(root.at("items").size() - jobs.size()) + l10n::tr(L" duplicates will be skipped.\n\n") +
			l10n::tr(L"yt-dlp will inspect ") + std::to_wstring(inspect) + l10n::tr(L" links. Downloads will stay idle. "
			L"Completed rows are history only. Check the destination folders before starting.");
		if(custom) message += l10n::tr(L"\n\nCustom arguments will remain disabled. Review them before enabling.");
		if(MessageBoxW(hwnd, message.c_str(), title, MB_YESNO | MB_DEFBUTTON2 | MB_ICONQUESTION) != IDYES) return;
		if(!idle()) return error(l10n::tr(L"The queue changed during import. Try again when idle."));
		const auto store = queue_store();
		for(auto &[url, data] : jobs)
		{
			const auto key = to_utf8(url);
			if(!store.save_data(key, std::move(data)) || !store.clear_done(key))
				return error(l10n::tr(L"Could not stage all rows for recovery. No items were added."));
		}
		for(const auto &[url, data] : jobs) add_url(url, false, false, 0, true);
		adjust_lbq_headers();
		queue_save();
		rebuild_view(true);
	}
	catch(const std::exception &)
	{
		error(importing ? l10n::tr(L"Cannot read this queue backup. Check the file, version and item settings.")
			: l10n::tr(L"Cannot export this queue. Check the links and item settings. Backups support up to 1000 items."));
	}
}

void GUI::update_queue_size()
{
	std::uint64_t total {0};
	size_t unknown {0};
	for(size_t cat {0}; cat < lbq.size_categ(); ++cat)
		for(auto item : lbq.at(cat))
		{
			const auto status {item.text(3)};
			if(status == "done" || status == "skip" || item.checked())
				continue;
			const auto &url {item.value<lbqval_t>().url};
			if(!bottoms.contains(url))
				continue;
			const auto &job = bottoms.at(url);
			if(job.queue_info_ready && !job.use_strfmt && !job.using_custom_fmt() && !job.vidinfo.empty())
			{
				auto field = [&](const char *key)
				{
					const auto it = job.vidinfo.find(key);
					return it != job.vidinfo.end() && it->is_string() ? it->get<std::string>() : std::string {"---"};
				};
				auto format = field("format_id"), note = field("resolution"), ext = field("ext");
				if(note == "---") note = field("format_note");
				if(job.mode == output_mode::subtitles)
				{
					format = l10n::tr("Subtitles");
					note = job.match_audio_language() ? l10n::tr("Audio language") : job.subtitle_languages();
					ext = job.sub_format.empty() ? conf.sub_format : job.sub_format;
					if(ext.empty()) ext = "Auto";
				}
				else if(job.audio_only())
				{
					format = l10n::tr("Audio");
					note = job.mode == output_mode::original_audio ? l10n::tr("Original or MP3") : l10n::tr("Best audio");
					ext = job.mode == output_mode::wav ? "wav" : job.mode == output_mode::mp3 ? "mp3" : "Auto";
				}
				else
				{
					if(job.max_height || has_companion(job.mode))
					{
						format = mode_names[static_cast<unsigned>(job.mode)];
						note = height_name(job.max_height);
					}
					if(job.container) ext = job.container == 1 ? "mp4" : "mkv";
					if(has_companion(job.mode)) ext += job.mode == output_mode::video_wav ? " + wav" :
						job.mode == output_mode::video_mp3 ? " + mp3" : " + audio";
				}
				if(item.text(5) != format) item.text(5, format);
				if(item.text(6) != note) item.text(6, note);
				if(item.text(7) != ext) item.text(7, ext);
			}
			const auto size {job.storage_estimate().output};
			const auto label {size ? '~' + util::int_to_filesize(*size, false) : "---"};
			if(item.text(8) != label)
				item.text(8, label);
			if(size && *size <= (std::numeric_limits<std::uint64_t>::max)() - total)
				total += *size;
			else
				++unknown;
		}

	std::string caption {l10n::tr("Remaining: ")};
	if(total)
		caption += '~' + util::int_to_filesize(total, false);
	else if(!unknown)
		caption += "0 B";
	if(unknown)
	{
		if(total)
			caption += " + ";
		caption += std::to_string(unknown) + l10n::tr(" unknown");
	}
	if(l_queue_size.caption() != caption)
		l_queue_size.caption(caption);
	rebuild_view();
}


bool GUI::queue_options_editable(nana::listbox::item_proxy item)
{
	const auto &url {item.value<lbqval_t>().url};
	return item.text(3) != "done" && bottoms.contains(url) && !bottoms.at(url).started &&
		!bottoms.at(url).pending_start;
}


void GUI::update_queue_options_caption()
{
	const auto selected {lbq.selected()};
	std::string caption {l10n::tr("Download options")};
	if(!conf.common_dl_options)
	{
		if(selected.size() == 1)
			caption += l10n::tr(" for queue item #") + lbq.at(selected.front()).text(0);
		else if(selected.size() > 1)
			caption += l10n::tr(" for ") + std::to_string(selected.size()) + l10n::tr(" selected items");
	}
	if(gpopt.caption() != caption)
		gpopt.caption(caption);
	show_btncopy(!conf.common_dl_options && selected.size() == 1 && lbq.item_count() > 1);
}


void GUI::queue_make_listbox()
{
	using namespace nana;
	using namespace util;
	using ::widgets::theme;

	lbq.sortable(false);
	lbq.hilight_checked(true);
	lbq.column_movable(false);
	lbq.typeface(paint::font_info {"Calibri", 12});
	l10n::queue_list = static_cast<nana::listbox *>(&lbq);
	lbq.scheme().item_height_ex = 8;
	lbq.append_header("#", scale(30));
	lbq.append_header(l10n::tr("Website"), scale(20 + !conf.col_site_text * 10) * conf.col_site_icon + scale(110) * conf.col_site_text);
	lbq.append_header(l10n::tr("Media title"), scale(584));
	lbq.append_header(l10n::tr("Status"), scale(116));
	lbq.append_header(l10n::tr("ETA"), scale(80));
	lbq.append_header("Format", scale(130));
	lbq.append_header(l10n::tr("Format note"), scale(150));
	lbq.append_header(l10n::tr("Ext"), scale(60));
	lbq.append_header(l10n::tr("Filesize"), scale(100));
	lbq.column_movable(false);
	lbq.column_resizable(false);
	lbq.column_at(4).visible(conf.col_eta);
	lbq.column_at(5).visible(conf.col_format);
	lbq.column_at(6).visible(conf.col_format_note);
	lbq.column_at(7).visible(conf.col_ext);
	lbq.column_at(8).visible(conf.col_fsize);
	lbq.column_at(0).text_align(align::center);
	lbq.at(0).inline_factory(1, pat::make_factory<inline_widget>());

	lbq.events().resized([this](const arg_resized &arg) { adjust_lbq_headers(); });

	lbq.events().dbl_click([this](const arg_mouse &arg)
	{
		if(arg.is_left_button())
		{
			const auto hovered {lbq.cast(point(arg.pos.x, arg.pos.y))};
			if(!hovered.empty() && !hovered.is_category())
			{
				show_output();
				lbq_can_drag = false;
			}
		}
	});

	lbq.events().mouse_down([this](const arg_mouse &arg)
	{
		const auto hovered {lbq.cast(point(arg.pos.x, arg.pos.y))};

		if(!hovered.is_category())
		{
			if(hovered.empty())
			{
				lbq_can_drag = false;
				if(arg.is_left_button() && !last_selected.empty())
				{
					if(arg.pos.y > dpi_scale(21)) // if below header
						last_selected.clear();
				}
			}
			else
			{
				auto hovitem {lbq.at(hovered)};
				auto url {hovitem.value<lbqval_t>().url};
				if(arg.button == mouse::left_button && !arg.ctrl && !arg.shift && url != qurl)
				{
					bottoms.show(url);
					outbox.current(url);
					qurl = url;
					l_url.update_caption();
				}

				if(lbq.selected().size() == 1)
				{
					lbq_can_drag = true;
					if(last_selected == url)
					{
						if(!hovitem.selected())
							hovitem.select(true);
					}
				}
				else lbq_can_drag = false;
			}
		}
	});

	lbq.events().selected([this](const arg_listbox &arg)
	{
		if(erasing_rows) return;
		const auto selected {lbq.selected()};
		if(selected.empty())
		{
			if(!arg.item.selected() && last_selected.empty())
				arg.item.select(true);
			else update_queue_options_caption();
			return;
		}

		auto anchor {lbq.at(selected.front())};
		last_selected = anchor.value<lbqval_t>().url;
		if(!conf.common_dl_options && selected.size() > 1)
		{
			for(const auto &pos : selected)
			{
				auto item {lbq.at(pos)};
				if(queue_options_editable(item))
				{
					anchor = item;
					if(item.value<lbqval_t>().url == qurl)
						break;
				}
			}
		}
		const auto url {anchor.value<lbqval_t>().url};
		outbox.current(url);
		if(url != qurl && bottoms.contains(url))
			bottoms.show(url);
		update_queue_options_caption();
		show_btnfmt(bottoms.contains(url) && bottoms.at(url).queue_info_ready && !bottoms.at(url).vidinfo.empty());
	});

	lbq.set_deselect([&](mouse btn) { return btn == mouse::left_button; });

	static color dragging_color {colors::green};
	static timer scroll_down_timer, scroll_up_timer;
	static bool dragging {false};

	lbq.events().mouse_move([this](const arg_mouse &arg)
	{
		const auto hovered {lbq.cast({arg.pos.x, arg.pos.y})};
		if(!arg.is_left_button() || !lbq_can_drag || last_selected.empty()) return;
		auto anchor = lbq.item_from_value(last_selected);
		if(anchor == lbq.empty_item || hovered.cat != anchor.pos().cat) return;
		dragging = true;

		const auto lines {3};
		bool autoscroll {true};
		const auto delay {std::chrono::milliseconds{25}};

		dragging_color = ::widgets::theme::is_dark() ? ::widgets::theme::path_link_fg : colors::green;
		lbq.auto_draw(false);
		auto lb {hovered.item != npos ? lbq.at(hovered.cat) : lbq.at(0)};
		auto selection {lbq.selected()};
		if(selection.empty())
		{
			if(hovered.item != npos)
			{
				lbq.at(hovered).select(true);
				selection = lbq.selected();
			}
		}
		if(selection.size() == 1)
		{
			const auto selected {selection[0]};
			if(hovered.item != npos && hovered.item != selected.item)
			{
				std::string seltext0 {lb.at(selected.item).text(0)},
					seltext1 {lb.at(selected.item).text(1)},
					seltext2 {lb.at(selected.item).text(2)},
					seltext3 {lb.at(selected.item).text(3)},
					seltext4 {lb.at(selected.item).text(4)},
					seltext5 {lb.at(selected.item).text(5)},
					seltext6 {lb.at(selected.item).text(6)},
					seltext7 {lb.at(selected.item).text(7)},
					seltext8 {lb.at(selected.item).text(8)};

				lbqval_t selval {lb.at(selected.item).value<lbqval_t>()};
				bool selcheck {lb.at(selected.item).checked()};

				auto hovitem {lb.at(hovered.item)};

				// moving item upward, pushing list downward below insertion point
				if(hovered.item < selected.item)
				{
					for(auto n {selected.item}; n > hovered.item; n--)
					{
						auto item {lb.at(n)}, prev_item {lb.at(n - 1)};
						const auto &val {prev_item.value<lbqval_t>()};
						item.value(val);
						item.text(1, prev_item.text(1));
						item.text(2, prev_item.text(2));
						item.text(3, prev_item.text(3));
						item.text(4, prev_item.text(4));
						item.text(5, prev_item.text(5));
						item.text(6, prev_item.text(6));
						item.text(7, prev_item.text(7));
						item.text(8, prev_item.text(8));
						item.check(prev_item.checked());
						item.fgcolor(item.checked() ? theme::list_check_highlight_fg : lbq.fgcolor());
						item.select(false);
					}
					if(autoscroll)
					{
						if(arg.pos.y / util::scale(27) <= 2)
						{
							if(!scroll_up_timer.started())
							{
								scroll_up_timer.elapse([&arg] {mouse_event(MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_WHEEL, arg.pos.x, arg.pos.y, WHEEL_DELTA, 0); });
								scroll_up_timer.interval(delay);
								if(scroll_down_timer.started()) scroll_down_timer.stop();
								lbq.scheme().mouse_wheel.lines = lines;
								scroll_up_timer.start();
							}
						}
						else
						{
							if(scroll_up_timer.started()) scroll_up_timer.stop();
							if(scroll_down_timer.started()) scroll_down_timer.stop();
							lbq.scheme().mouse_wheel.lines = lines;
						}
					}
				}

				// moving item downward, pushing list upward above insertion point
				else
				{
					for(auto n(selected.item); n < hovered.item; n++)
					{
						auto item {lb.at(n)}, next_item {lb.at(n + 1)};
						const auto &val {next_item.value<lbqval_t>()};
						item.value(val);
						item.text(1, next_item.text(1));
						item.text(2, next_item.text(2));
						item.text(3, next_item.text(3));
						item.text(4, next_item.text(4));
						item.text(5, next_item.text(5));
						item.text(6, next_item.text(6));
						item.text(7, next_item.text(7));
						item.text(8, next_item.text(8));
						item.check(next_item.checked());
						item.fgcolor(item.checked() ? theme::list_check_highlight_fg : lbq.fgcolor());
						item.select(false);
					}
					if(autoscroll)
					{
						if(arg.pos.y > lbq.size().height - 2 * util::scale(27))
						{
							if(!scroll_down_timer.started())
							{
								scroll_down_timer.elapse([&arg]
								{
									mouse_event(MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_WHEEL, arg.pos.x, arg.pos.y, -WHEEL_DELTA, 0);
								});
								scroll_down_timer.interval(delay);
								if(scroll_up_timer.started()) scroll_up_timer.stop();
								lbq.scheme().mouse_wheel.lines = lines;
								scroll_down_timer.start();
							}
						}
						else
						{
							if(scroll_up_timer.started()) scroll_up_timer.stop();
							if(scroll_down_timer.started()) scroll_down_timer.stop();
							lbq.scheme().mouse_wheel.lines = lines;
						}
					}
				}
				hovitem.value(selval);
				hovitem.check(selcheck);
				hovitem.text(1, seltext1);
				hovitem.text(2, seltext2);
				hovitem.text(3, seltext3);
				hovitem.text(4, seltext4);
				hovitem.text(5, seltext5);
				hovitem.text(6, seltext6);
				hovitem.text(7, seltext7);
				hovitem.text(8, seltext8);
				hovitem.select(true);
				hovitem.fgcolor(dragging_color);
				update_queue_options_caption();
				lbq.auto_draw(true);
			}
		}
	});

	static auto dragstop_fn = [this]
	{
		dragging = lbq_can_drag = false;
		auto sel {lbq.selected()};
		if(sel.empty()) return;
		auto selitem {lbq.at(sel[0])};
		selitem.fgcolor(selitem.checked() ? theme::list_check_highlight_fg : lbq.fgcolor());
		lbq.auto_draw(true);
		if(scroll_up_timer.started()) scroll_up_timer.stop();
		if(scroll_down_timer.started()) scroll_down_timer.stop();
		lbq.scheme().mouse_wheel.lines = 3;
	};

	lbq.events().mouse_up([this](const arg_mouse &arg)
	{
		if(arg.is_left_button() && dragging)
			dragstop_fn();
		else if(arg.button == mouse::right_button)
		{
			queue_pop_menu(lbq.pos().x + arg.pos.x, lbq.pos().y + arg.pos.y);
		}
	});

	lbq.events().mouse_leave([this]
	{
		if(queue_panel.visible())
			if(GetAsyncKeyState(GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON) & 0xff00)
				dragstop_fn();
	});
}


void GUI::queue_pop_menu(int x, int y)
{
	using namespace nana;

	if(removing_items || queue_menu_open || loading_cached_items) return;
	std::optional<removal> action;
	std::optional<queue_export::scope> export_scope;
	std::optional<bool> backup;
	::widgets::Menu m;
	m.item_pixels(24);
	auto sel {lbq.selected()};
	if(!sel.empty())
	{
		if(sel.size() == 1)
		{
			auto item {lbq.at(sel.front())};
			auto item_name {l10n::tr("item #") + item.text(0)};
			auto url {item.value<lbqval_t>().url};
			auto &bottom {bottoms.current()};
			const auto is_live {bottom.vidinfo_contains("is_live") && bottom.vidinfo["is_live"] ||
							   bottom.vidinfo_contains("live_status") && bottom.vidinfo["live_status"] == "is_live"};
			if(vidsel_item.m)
				vidsel_item.m = &m;

			update_download_controls();
			const auto verb = selection_action == download_action::stop ? l10n::tr("Stop ") :
				selection_action == download_action::retry ? l10n::tr("Retry ") : l10n::tr("Start ");
			m.append(verb + item_name, [this](menu::item_proxy) { on_btn_dl(); }).enabled(btndl.enabled());
			m.append(l10n::tr("Remove ") + item_name, [&](menu::item_proxy) { action = removal::selected; });

			m.append_splitter();
			m.append(l10n::tr("Show in File Explorer"), [this, url](menu::item_proxy)
			{
				if(!show_in_explorer(bottoms.at(url).outputs))
				{
					::widgets::msgbox message {*this, l10n::tr("Show in File Explorer")};
					message.icon(MB_ICONWARNING) << l10n::tr("Could not select the recorded files. They may have been moved, changed or removed.");
					message();
				}
			}).enabled(!bottom.outputs.empty());

			m.append(l10n::tr("Open destination folder"), [&, this](menu::item_proxy)
			{
				ShellExecuteW(hwnd, L"open", bottom.outpath.c_str(), nullptr, nullptr, SW_NORMAL);
			});

			if(!bottom.outputs.empty()) m.append(l10n::tr("Open file of ") + item_name, [this, url](menu::item_proxy)
			{
				const auto &file = bottoms.at(url).outputs.front();
				if(output_files::unchanged(file))
					ShellExecuteW(hwnd, L"open", file.path.c_str(), nullptr, nullptr, SW_NORMAL);
				else
				{
					::widgets::msgbox message {*this, l10n::tr("Open file")};
					message.icon(MB_ICONWARNING) << l10n::tr("The recorded file is missing or has changed.");
					message();
				}
			});

			if(queue_options_editable(item) && !bottom.is_ytplaylist && !bottom.is_bcplaylist && !bottom.is_ytchan &&
				!bottom.is_yttab && !bottom.is_bcchan)
			{
				m.append(l10n::tr("Set file name of ") + item_name, [&](menu::item_proxy)
				{
					bottom.browse_for_filename();
				});
			}

			if(!bottom.outfile.empty() && queue_options_editable(item))
			{
				m.append(l10n::tr("Clear custom filename"), [&](menu::item_proxy)
				{
					bottom.outfile.clear();
					l_outpath.tooltip("");
				});
			}

			if(item.text(3) != "error" || !bottom.vidinfo.empty())
			{
				m.append_splitter();
				if(bottom.is_ytplaylist || bottom.is_bcplaylist || bottom.is_scplaylist || bottom.is_gen_playlist)
				{
					auto count {bottom.playlist_selection.size()};
					std::string item_text {(bottom.is_ytplaylist || bottom.is_gen_playlist ? l10n::tr("Select videos (") : l10n::tr("Select songs (")) + (count && !bottom.playlist_info.empty() ?
						std::to_string(bottom.playlist_selected()) + '/' + std::to_string(count) + ")" : l10n::tr("getting data...)"))};

					auto mitem = m.append(item_text, [this](menu::item_proxy)
					{
						fm_playlist();
					}).enabled(count && !bottom.playlist_info.empty());

					if(!count || bottom.playlist_info.empty())
					{
						mitem.enabled(false);
						vidsel_item = {&m, mitem.index()};
					}
					else m.append(l10n::tr("Split playlist (add videos to queue)"), [&, count, url, item](menu::item_proxy)
					{
						lbq.item_from_value(url).select(false);
						split_source = url;
						lbq.auto_draw(false);
						auto cat {lbq.append(item.text(2))};
						cat.inline_factory(1, nana::pat::make_factory<inline_widget>());
						for(unsigned n {0}; n < count; n++)
						{
							if(bottom.playlist_selection[n])
							{
								auto url {to_wstring(bottom.playlist_info["entries"][n]["url"].get<std::string>())};
								add_url(url, false, false, cat.position());
							}
						}
						queue_save();
						lbq.auto_draw(true);
					}).enabled(!bottom.started && !bottom.pending_start && split_source.empty());
				}
				else if(bottom.is_yttab)
				{
					m.append(l10n::tr("Treat as playlist"), [&, url](menu::item_proxy)
					{
						bottom.is_ytplaylist = true;
						add_url(url, true);
					}).enabled(item.text(2) != "...");
				}
				else if(!bottom.is_ytchan && !bottom.is_bcchan && !is_live && item.text(2).find("[live event scheduled to begin in") != 0)
				{
					m.append(l10n::tr("Download sections"), [this](menu::item_proxy)
					{
						if(!warn_locked(qurl)) fm_sections();
					});
				}

				if(item.text(2) == "..." && !bottom.is_ytchan)
				{
					m.append(l10n::tr("Select formats"), [this](menu::item_proxy) { fm_formats(); }).enabled(false);
					m.append(l10n::tr("Select subtitles"), [this](menu::item_proxy) { fm_subs(); }).enabled(false);
				}
				else if(bottom.queue_info_ready && item.text(3) != "done")
				{
					m.append(l10n::tr("Select formats"), [this](menu::item_proxy)
					{
						fm_formats();
					});
					m.append(l10n::tr("Select subtitles"), [this](menu::item_proxy) { fm_subs(); }).enabled(queue_options_editable(item));
				}

				auto jitem = m.append(l10n::tr("View JSON data"), [this](menu::item_proxy)
				{
					fm_json();
				});
				jitem.enabled(item.text(2) != "...");
				if(!jitem.enabled())
					vidsel_item = {&m, vidsel_item.pos};				
			}

			if(item.text(2) != "..." && !bottom.started && !bottom.pending_start)
			{
				m.append(l10n::tr("Refresh (reacquire data)"), [&, url](menu::item_proxy ip)
				{
					vidsel_item = {&m, vidsel_item.pos};
					show_btnfmt(false);
					add_url(url, true, false);
				});
			}

			if(!bottom.started && item.text(3) != "done" && item.text(3) != "error")
				m.append(l10n::tr("Do not download"), [this, url](menu::item_proxy)
				{
					auto item = lbq.item_from_value(url);
					if(item == lbq.empty_item || bottoms.at(url).started ||
						item.text(3) == "done" || item.text(3) == "error") return;
					item.check(!item.checked());
					if(item.checked())
						item.text(3, "skip");
					else item.text(3, "queued");
					lbq.refresh_theme();
					taskbar_overall_progress();
				}).checked(item.checked());
		}
		else
		{
			bool can_start {false}, can_stop {false}, can_retry {false};
			std::vector<drawerbase::listbox::item_proxy> startables_not_done, skippers;

			for(auto &ip : sel)
			{
				auto item {lbq.at(ip)};
				auto url {item.value<lbqval_t>().url};
				const auto &job {bottoms.at(url)};
				if(job.started || job.pending_start)
					can_stop = true;
				else if(item.checked())
					skippers.push_back(item);
				else if(item.text(3) == "error")
					can_retry = true;
				else if(item.text(3) != "done")
				{
					can_start |= job.queue_info_ready;
					startables_not_done.push_back(item);
				}
			}

			if(can_start)
				m.append(l10n::tr("Start selected"), [this](menu::item_proxy) { request_downloads(true); });
			if(can_stop)
				m.append(l10n::tr("Stop selected"), [this](menu::item_proxy) { stop_downloads(true); });
			if(can_retry)
				m.append(l10n::tr("Retry failed selection"), [this](menu::item_proxy) { request_downloads(true, true); });

			m.append(l10n::tr("Remove selected"), [&](menu::item_proxy) { action = removal::selected; });

			m.append(l10n::tr("Refresh selected"), [&, sel](menu::item_proxy)
			{
				vidsel_item = {&m, sel.front().item};
				for(auto &el : sel)
				{
					auto item {lbq.at(el)};
					auto url {item.value<lbqval_t>().url};
					show_btnfmt(false);
					add_url(url, true);
				}
			});

			if(!skippers.empty() || !startables_not_done.empty())
				m.append_splitter();

			if((startables_not_done.empty() || skippers.empty()) && (!startables_not_done.empty() || !skippers.empty()))
			{
				m.append(l10n::tr("Do not download"), [skippers, startables_not_done, this](menu::item_proxy)
				{
					bool check {false};
					if(startables_not_done.empty())
						check = true;
					auto &src {check ? skippers : startables_not_done};
					check = !check;
					for(auto item : src)
					{
						item.text(3, check ? "skip" : "queued");
						item.check(check);
					}
					lbq.refresh_theme();
					taskbar_overall_progress();
				}).checked(startables_not_done.empty());
			}
			else
			{
				if(!startables_not_done.empty())
				{
					m.append(l10n::tr("Do not download"), [startables_not_done, this](menu::item_proxy)
					{
						lbq.auto_draw(false);
						for(auto item : startables_not_done)
						{
							item.text(3, "skip");
							item.check(true);
						}
						lbq.refresh_theme();
					});
				}

				if(!skippers.empty())
				{
					m.append(l10n::tr("Make downloadable"), [skippers, this](menu::item_proxy)
					{
						lbq.auto_draw(false);
						for(auto item : skippers)
						{
							item.text(3, "queued");
							item.check(false);
						}
						lbq.refresh_theme();
					});
				}

				if(!skippers.empty() && !startables_not_done.empty())
				{
					m.append(l10n::tr("Toggle download ability"), [startables_not_done, skippers, this](menu::item_proxy)
					{
						lbq.auto_draw(false);
						for(auto item : startables_not_done)
						{
							item.text(3, "skip");
							item.check(true);
						}
						for(auto item : skippers)
						{
							item.text(3, "queued");
							item.check(false);
						}
						lbq.refresh_theme();
					});
				}
			}
		}

		m.append_splitter();
	}

	if(lbq.item_count())
	{
		m.append(l10n::tr("Export queue backup..."), [&](menu::item_proxy) { backup = false; });
		auto exports = m.create_sub_menu(m.append(l10n::tr("Export links to TXT")).index());
		exports->append(l10n::tr("Unfinished (exclude skipped)"), [&](menu::item_proxy) { export_scope = queue_export::scope::unfinished; });
		exports->append(l10n::tr("Selected"), [&](menu::item_proxy) { export_scope = queue_export::scope::selected; }).enabled(!sel.empty());
		exports->append(l10n::tr("Entire queue"), [&](menu::item_proxy) { export_scope = queue_export::scope::all; });
		m.append_splitter();
		bool completed = false;
		for(size_t cat = 0; cat < lbq.size_categ(); ++cat)
			for(auto row : lbq.at(cat))
				completed |= row.text(3) == "done";
		if(!sel.empty() && sel.front().cat && std::all_of(sel.begin(), sel.end(),
			[&](const auto &row) { return row.cat == sel.front().cat; }))
			m.append(l10n::tr("Remove this playlist"), [&](menu::item_proxy) { action = removal::group; });
		m.append(l10n::tr("Remove completed items"), [&](menu::item_proxy) { action = removal::completed; }).enabled(completed);
		m.append(l10n::tr("Clear queue"), [&](menu::item_proxy) { action = removal::all; });
		m.append_splitter();
	}
	update_download_controls();
	m.append(l10n::tr("Import queue backup..."), [&](menu::item_proxy) { backup = true; });
	m.append_splitter();
	m.append(l10n::tr("Start queue"), [this](menu::item_proxy) { request_downloads(false); }).enabled(btn_start_queue.enabled());
	m.append(l10n::tr("Stop queue"), [this](menu::item_proxy) { stop_downloads(false); }).enabled(btn_stop_queue.enabled());
	m.append_splitter();

	auto update_inline_widgets = [this]
	{
		lbq.auto_draw(false);
		for(auto cat {0}; cat < lbq.size_categ(); cat++)
			for(auto item : lbq.at(cat))
				item.text(1, '%' + std::to_string(conf.col_site_icon + conf.col_site_text * 2) + item.text(1));
		lbq.auto_draw(true);
		adjust_lbq_headers();
	};

	make_columns_menu(m.create_sub_menu(m.append(l10n::tr("Extra columns")).index()));
	if(detailed)
	{
		auto m2 {m.create_sub_menu(m.append(l10n::tr("Website column")).index())};

		m2->append(l10n::tr("Link icon"), [&](menu::item_proxy)
		{
			conf.col_site_icon = !conf.col_site_icon;
			update_inline_widgets();
		}).checked(conf.col_site_icon);

		m2->append(l10n::tr("Text"), [&](menu::item_proxy)
		{
			conf.col_site_text = !conf.col_site_text;
			update_inline_widgets();
		}).checked(conf.col_site_text);
	}

	m.append_splitter();
	auto m3 {m.create_sub_menu(m.append(l10n::tr("When finished...")).index())};

	auto warning_msg = [this](std::string action)
	{
		::widgets::msgbox mbox {*this, title};
		mbox << l10n::tr("The process does not seem to have shutdown privilege, possibly because it's running in a non-administrator "
			"user session. The program will attempt to ") << action << l10n::tr(", but it might fail.");
		mbox.icon(MB_ICONEXCLAMATION)();
	};

	m3->append(l10n::tr("Shutdown"), [&](menu::item_proxy)
	{
		pwr_shutdown = !pwr_shutdown;
		pwr_hibernate = false;
		pwr_sleep = false;
		close_when_finished = false;
		if(pwr_shutdown && !pwr_can_shutdown) warning_msg(l10n::tr("shut down the system"));
	}).checked(pwr_shutdown);

	m3->append(l10n::tr("Hibernate"), [&](menu::item_proxy)
	{
		pwr_hibernate = !pwr_hibernate;
		pwr_sleep = false;
		pwr_shutdown = false;
		close_when_finished = false;
		if(pwr_hibernate && !pwr_can_shutdown) warning_msg(l10n::tr("initiate hibernation"));
	}).checked(pwr_hibernate).enabled(util::pwr_can_hibernate());

	m3->append(l10n::tr("Sleep"), [&](menu::item_proxy)
	{
		pwr_sleep = !pwr_sleep;
		pwr_hibernate = false;
		pwr_shutdown = false;
		close_when_finished = false;
		if(pwr_sleep && !pwr_can_shutdown) warning_msg(l10n::tr("put the system to sleep"));
	}).checked(pwr_sleep);

	m3->append(l10n::tr("Exit"), [&](menu::item_proxy)
	{
		close_when_finished = !close_when_finished;
		pwr_hibernate = false;
		pwr_shutdown = false;
		pwr_sleep = false;
	}).checked(close_when_finished);


	queue_menu_open = true;
	m.popup_await(queue_panel, x, y);
	queue_menu_open = false;
	vidsel_item.m = nullptr;
	if(backup) return backup_queue(*backup);
	if(action) confirm_removal(*action);
	if(export_scope)
	{
		std::vector<queue_export::row> rows;
		for(size_t cat = 0; cat < lbq.size_categ(); ++cat)
			for(auto row : lbq.at(cat))
				rows.push_back({to_utf8(row.value<lbqval_t>().url), row.selected(),
					row.text(3) == "done", row.checked() || row.text(3) == "skip"});
		export_links(hwnd, rows, *export_scope);
	}
}


bool GUI::workers_stopped(const std::wstring &url)
{
	auto &job = bottoms.at(url);
	auto stopped = [](std::thread &thread)
	{
		return !thread.joinable() || WaitForSingleObject(thread.native_handle(), 0) == WAIT_OBJECT_0;
	};
	return stopped(job.info_thread) && stopped(job.dl_thread);
}


void GUI::clear_automatic_items()
{
	if(removing_items || queue_menu_open || (split_source.empty() && !conf.cb_clear_done)) return;
	std::unique_lock access {queue_access::mutex, std::try_to_lock};
	if(!access.owns_lock()) return;
	// These two internal actions only discard queue records. They never touch files.
	std::unordered_set<std::wstring> requests;
	for(size_t cat = 0; cat < lbq.size_categ(); ++cat)
		for(auto item : lbq.at(cat))
		{
			const auto &url = item.value<lbqval_t>().url;
			if((url == split_source || (conf.cb_clear_done && item.text(3) == "done" &&
				!bottoms.at(url).keep_completed)) && workers_stopped(url))
				requests.insert(url);
		}
	if(!requests.empty()) erase_rows(requests);
}


// Requires exclusive queue access and stopped workers for every target.
void GUI::erase_rows(const std::unordered_set<std::wstring> &requests)
{
	if(requests.empty())
	{
		queue_save();
		return;
	}
	erasing_rows = true;
	std::wstring survivor;
	for(size_t cat = 0; cat < lbq.size_categ(); ++cat)
		for(auto item : lbq.at(cat))
		{
			const auto url = item.value<lbqval_t>().url;
			if(!requests.contains(url))
				if(survivor.empty() || url == qurl) survivor = url;
		}
	lbq.auto_draw(false);
	bottoms.show(survivor);
	outbox.current(survivor);
	last_selected.clear();
	lbq_can_drag = false;
	for(const auto &url : requests)
	{
		auto item = lbq.item_from_value(url);
		if(item == lbq.empty_item) continue;
		if(url == split_source) split_source.clear();
		auto &bottom = bottoms.at(url);
		if(bottom.timer_proc.started()) bottom.timer_proc.stop();
		if(bottom.info_thread.joinable()) bottom.info_thread.join();
		if(bottom.dl_thread.joinable()) bottom.dl_thread.join();
		lbq.erase(item);
		bottoms.erase(url);
		outbox.erase(url);
	}
	for(size_t cat = lbq.size_categ(); cat-- > 0;)
	{
		if(cat && !lbq.size_item(cat)) lbq.erase(cat);
		else
		{
			size_t index = 0;
			for(auto item : lbq.at(cat)) item.text(0, std::to_string(++index));
		}
	}
	erasing_rows = false;
	if(!survivor.empty())
	{
		last_selected = survivor;
		lbq.item_from_value(survivor).select(true);
	}
	taskbar_overall_progress();
	adjust_lbq_headers();
	lbq.auto_draw(true);
	queue_save();
}


void GUI::make_columns_menu(nana::menu *m)
{
	using namespace nana;

	if(m)
	{
		m->append("Format", [this](menu::item_proxy ip)
		{
			conf.col_format = !conf.col_format;
			ip.checked(conf.col_format);
			lbq.auto_draw(false);
			lbq.column_at(5).visible(conf.col_format);
			adjust_lbq_headers();
			lbq.auto_draw(true);
			rebuild_view(true);
			save_queue = true;
		}).checked(conf.col_format);

		if(!detailed) return;
		m->append(l10n::tr("ETA"), [this](menu::item_proxy ip)
		{
			conf.col_eta = !conf.col_eta;
			ip.checked(conf.col_eta);
			lbq.auto_draw(false);
			lbq.column_at(4).visible(conf.col_eta);
			adjust_lbq_headers();
			lbq.auto_draw(true);
		}).checked(conf.col_eta);

		m->append(l10n::tr("Format note"), [this](menu::item_proxy ip)
		{
			conf.col_format_note = !conf.col_format_note;
			ip.checked(conf.col_format_note);
			lbq.auto_draw(false);
			lbq.column_at(6).visible(conf.col_format_note);
			adjust_lbq_headers();
			lbq.auto_draw(true);
		}).checked(conf.col_format_note);

		m->append(l10n::tr("Ext"), [this](menu::item_proxy ip)
		{
			conf.col_ext = !conf.col_ext;
			ip.checked(conf.col_ext);
			lbq.auto_draw(false);
			lbq.column_at(7).visible(conf.col_ext);
			adjust_lbq_headers();
			lbq.auto_draw(true);
		}).checked(conf.col_ext);

		m->append(l10n::tr("Filesize"), [this](menu::item_proxy ip)
		{
			conf.col_fsize = !conf.col_fsize;
			ip.checked(conf.col_fsize);
			lbq.auto_draw(false);
			lbq.column_at(8).visible(conf.col_fsize);
			adjust_lbq_headers();
			lbq.auto_draw(true);
		}).checked(conf.col_fsize);
	}
}


void GUI::init_qitems()
{
	const auto saved_queue {conf.unfinished_queue_items};
	const auto store {queue_store()};
	auto legacy = queue_storage::read_json(infopath);
	bool migrated {legacy.is_object()}, found_completed {false};
	std::unordered_set<std::string> keep;

	lbq.auto_draw(false);
	for(const auto &[name, urls] : saved_queue)
	{
		size_t cat {0};
		for(const auto &url : urls)
		{
			if(store.is_done(url))
			{
				found_completed = true;
				continue;
			}
			keep.insert(queue_storage::key(url));
			if(legacy.contains(url) && !store.has_data(url) && !store.save_data(url, std::move(legacy[url])))
			{
				migrated = false;
				queue_write_failed = true;
			}
			if(!name.empty() && !cat)
			{
				auto category {lbq.append(name)};
				category.inline_factory(1, nana::pat::make_factory<inline_widget>());
				cat = category.position();
			}
			add_url(nana::to_wstring(url), false, false, cat, true);
		}
	}
	if(migrated)
	{
		std::error_code ec;
		fs::remove(infopath, ec);
	}

	queue_loaded = true;
	if(found_completed && !queue_save())
		for(const auto &[name, urls] : saved_queue)
			for(const auto &url : urls)
				keep.insert(queue_storage::key(url));
	// Active information workers may already be writing temporary files.
	store.prune(keep);

	if(!lbq.item_count())
		items_initialized = true;
	lbq.auto_draw(true);
	adjust_lbq_headers();
}


bool GUI::queue_save()
{
	if(std::this_thread::get_id() != main_thread_id)
	{
		save_queue = true;
		return true;
	}
	if(!queue_loaded || !fn_write_conf)
		return true;

	conf.unfinished_queue_items.clear();
	for(size_t cat {0}; cat < lbq.size_categ(); cat++)
	{
		auto icat {lbq.at(cat)};
		std::vector<std::string> urls;
		for(auto item : icat)
		{
			const auto status {item.text(3)};
			if(status != "done" || bottoms.at(item.value<lbqval_t>()).keep_completed)
				urls.push_back(nana::to_utf8(item.value<lbqval_t>().url));
		}
		if(!urls.empty())
			conf.unfinished_queue_items.emplace_back(icat.text(), std::move(urls));
	}
	if(fn_write_conf())
		return true;

	queue_write_failed = true;
	return false;
}


void GUI::queue_save_item(gui_bottom &bottom, const qline_t &columns, bool include_output)
{
	const bool pending = !bottom.keep_completed && bottom.vidinfo.empty() && bottom.playlist_info.empty() && columns[2] != "error";

	try
	{
		nlohmann::json data;
		bottom.to_json(data, include_output);
		if(pending) data["pending_inspection"] = true;
		const auto &status {columns[2]};
		const bool idle {(status == "done" && bottom.keep_completed) || status == "skip" ||
			status == "error" || status.starts_with("stopped")};
		data["columns"] = {
			{"website", columns[0]}, {"title", columns[1]}, {"status", idle ? status : "queued"},
			{"eta", idle ? columns[3] : "---"}, {"format", columns[4]},
			{"format_note", columns[5]}, {"ext", columns[6]}, {"fsize", columns[7]}
		};
		if(!queue_store().save_data(nana::to_utf8(bottom.url), std::move(data),
			std::this_thread::get_id() != main_thread_id))
			queue_write_failed = true;
	}
	catch(const std::exception &e)
	{
		queue_storage::report(infopath.parent_path() / "unfinished_qitems", e.what());
		queue_write_failed = true;
	}
}


bool GUI::queue_save_data()
{
	for(size_t cat {0}; cat < lbq.size_categ(); cat++)
		for(auto item : lbq.at(cat))
		{
			const auto status {item.text(3)};
			if(status == "done")
				continue;
			auto &bottom {bottoms.at(item.value<lbqval_t>())};
			if((bottom.queue_info_ready || status == "error") && !bottom.started && !bottom.dl_thread.joinable())
				queue_save_item(bottom, {item.text(1), item.text(2), status, item.text(4),
					item.text(5), item.text(6), item.text(7), item.text(8)}, true);
		}
	return queue_save();
}
