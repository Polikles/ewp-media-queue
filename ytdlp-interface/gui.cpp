#include "gui.hpp"
#include "queue_access.hpp"
#include "transfer_progress.hpp"
#include "diagnostics.hpp"
#include "icons.hpp"
#include "intake.hpp"

#include <regex>
#include <set>
#include <codecvt>
#include <algorithm>
#include <nana/system/platform.hpp>
#include <sys/types.h>
#include <sys/stat.h>

settings_t GUI::conf;
std::unordered_map<std::string, settings_t> GUI::conf_presets;
nana::internationalization GUI::lang;


GUI::GUI() : themed_form {std::bind(&GUI::apply_theme, this, std::placeholders::_1)}
{
	using namespace nana;
	main_thread_id = std::this_thread::get_id();

	make_message_handlers();
	pwr_can_shutdown = util::pwr_enable_shutdown_privilege();

	SYSTEM_INFO sysinfo;
	GetSystemInfo(&sysinfo);
	number_of_processors = sysinfo.dwNumberOfProcessors;

	std::wstring modpath(4096, '\0');
	modpath.resize(GetModuleFileNameW(0, &modpath.front(), modpath.size()));
	self_path = modpath;
	modpath.erase(modpath.rfind('\\'));
	appdir = modpath;

	if(conf.ffmpeg_path.empty())
	{
		if(fs::exists(appdir / "ffmpeg.exe"))
			conf.ffmpeg_path = ".\\";
		else if(!conf.ytdlp_path.empty())
		{
			auto tmp {fs::path {conf.ytdlp_path}.replace_filename("ffmpeg.exe")};
			if(fs::exists(tmp))
				conf.ffmpeg_path = tmp.parent_path();
		}
	}

	tmsg.interval(std::chrono::milliseconds {300});
	tmsg.elapse([this]
	{
		if(!tmsg_text.empty())
		{
			if(api::is_window(tmsg_parent))
			{
				::widgets::msgbox mbox {tmsg_parent, tmsg_title};
				mbox.icon(MB_ICONERROR) << tmsg_text;
				tmsg_text.clear();
				tmsg_title.clear();
				mbox();
			}
		}
	});
	tmsg.start();

	tqueue.interval(std::chrono::milliseconds {350});
	tqueue.elapse([this]
	{
		if(g_exiting || removing_items)
			return;
		if(!engine_install.valid() && !pending_review_links.empty() && queue_loaded && !loading_cached_items && !adding_links && IsWindowEnabled(hwnd))
		{
			std::wstring links;
			links.swap(pending_review_links);
			fm_add_links(std::move(links));
			return;
		}
		pump_downloads();
		if(g_exiting) return;
		clear_automatic_items();
		update_queue_size();
		if(start_suspend_fm)
		{
			start_suspend_fm = false;
			fm_suspend();
		}
		if(save_queue.exchange(false))
			queue_save();
		if(queue_write_failed && !queue_write_warning_shown)
		{
			queue_write_warning_shown = true;
			tmsg_parent = *this;
			tmsg_title = l10n::tr("Queue recovery");
			tmsg_text = l10n::tr("Some queue changes could not be saved.\n\n") + queue_storage::error_message();
		}
	});
	tqueue.start();

	t_url_flash.interval(std::chrono::milliseconds {10});
	t_url_flash.elapse([this]
	{
		static double steps {1000};
		static int iterations {0};
		static bool increasing {false};
		l_url.fgcolor(::widgets::theme::path_link_fg.blend(::widgets::theme::fmbg, 1.0 - steps / 1000));
		if(increasing)
			steps += 100;
		else steps -= 150;
		if(steps == 1000)
		{
			iterations++;
			increasing = false;
		}
		if(steps <= 0)
		{
			steps = 0;
			increasing = true;
		}
		if(iterations == 2)
		{
			steps = 0;
			iterations = 0;
			increasing = true;
			l_url.fgcolor(::widgets::theme::path_link_fg);
			t_url_flash.stop();
		}
	});

	t_load_qitem_data.interval(std::chrono::milliseconds {0});
	t_load_qitem_data.elapse([this]
	{
		t_load_qitem_data.stop();
		init_qitems();

		if(!conf.url_passed_as_arg.empty())
			add_external_link(conf.url_passed_as_arg);
	});
	t_load_qitem_data.start();

	if(conf.cbtheme == 2)
	{
		if(system_supports_darkmode())
			system_theme(true);
		else conf.cbtheme = 1;
	}
	else if(conf.cbtheme == 0) dark_theme(true);
	if(conf.cbtheme == 1) dark_theme(false);

	caption(title);
	snap(conf.cbsnap);
	make_form();
	g_log.make_form(*this);
	RegisterDragDrop(hwnd, this);

	if(system_theme())
		apply_theme(is_system_theme_dark());
	else apply_theme(dark_theme());

	get_versions();
	updater_t2.interval(std::chrono::milliseconds {200});
	updater_t2.elapse([this] { poll_engine(); });
	updater_t2.start();
	check_engine(conf.check_yt_dlp_on_startup);

	use_ffmpeg_location = !ffmpeg_location_in_conf_file();

	center(MINW, MINH);
	show_queue(false);
	if(conf.gpopt_hidden)
	{
		expcol.events().click.emit({}, expcol);
		if(conf.winrect.empty())
			center();
	}
	auto sz {api::window_outline_size(*this)};
	minw = sz.width;
	minh = sz.height;
	if(!conf.winrect.empty())
	{
		// Saved values are client pixels at the previous DPI. The minimum
		// client size has already been scaled by center() for this display.
		const auto minimum = size();
		const auto old_dpi = conf.dpi ? conf.dpi : 96;
		auto restored = conf.winrect;
		restored.width = dpi_scale(restored.width, old_dpi);
		restored.height = dpi_scale(restored.height, old_dpi);
		if(!conf.cbminw && restored.width < minimum.width) restored.width = minimum.width;
		if(restored.height < minimum.height) restored.height = minimum.height;
		move(restored);
		size(restored.dimension());
	}
	else center(1000, 703);

	// Preserve the saved monitor where possible and keep the frame reachable
	// when the work area or scale has changed, including negative origins.
	RECT frame {};
	MONITORINFO monitor {};
	monitor.cbSize = sizeof(monitor);
	if(GetWindowRect(hwnd, &frame) &&
		GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &monitor))
	{
		const auto &area = monitor.rcWork;
		const auto width = (std::min)(frame.right - frame.left, area.right - area.left);
		const auto height = (std::min)(frame.bottom - frame.top, area.bottom - area.top);
		minw = (std::min)(minw, area.right - area.left);
		minh = (std::min)(minh, area.bottom - area.top);
		const auto x = std::clamp(frame.left, area.left, area.right - width);
		const auto y = std::clamp(frame.top, area.top, area.bottom - height);
		SetWindowPos(hwnd, nullptr, x, y, width, height, SWP_NOZORDER | SWP_NOACTIVATE);
	}
	bring_top(true);
	if(conf.zoomed) zoom(true);

	auto m {GetSystemMenu(hwnd, FALSE)};
	if(m)
	{
		MENUITEMINFOW i {0};
		i.cbSize = sizeof i;
		i.fMask = MIIM_FTYPE | MIIM_STRING | MIIM_ID;
		i.fType = MFT_STRING;
		i.wID = 1337;
		i.dwTypeData = const_cast<wchar_t *>(l10n::tr(L"Reset size and position\tCtrl+Num0"));
		InsertMenuItemW(m, SC_CLOSE, FALSE, &i);
		i.dwTypeData = const_cast<wchar_t *>(l10n::tr(L"Close\tEsc, Alt+F4"));
		i.fMask = MIIM_STRING;
		SetMenuItemInfoW(m, SC_CLOSE, FALSE, &i);
	}
}


void GUI::start_download(std::wstring url)
{
	using widgets::theme;
	auto &bottom {bottoms.at(url)};
	auto &tbpipe {outbox};
	auto &tbpipe_overlay {overlay};
	auto &working {bottom.working};
	auto &graceful_exit {bottom.graceful_exit};

	if(!bottom.started)
	{
		bottom.finished = false;
		bottom.live_bytes = 0;
		bottom.retain_result = !conf.cb_clear_done;
		bottom.received_format.clear();
		bottom.received_size.clear();
		bottom.succeeded = false;
		bottom.released_slot = false;
		working = true;
		bottom.started = true;
		bottom.idx_error = 0;
		taskbar_overall_progress();
		auto item {lbq.item_from_value(url)};
		if(item.text(3) == "done" || item.text(3) == "error")
		{
			if(!queue_store().clear_done(nana::to_utf8(url)))
				queue_write_failed = true;
			lbq.set_line_text(url, {"", "", "queued", "", "", "", "", ""}, false);
			queue_save();
		}
		if(item.checked())
		{
			item.check(false);
			item.fgcolor(lbq.fgcolor());
		}
		if(tbpipe.current() == url)
		{
			tbpipe.clear();
			if(tbpipe_overlay.visible() && btnq.caption() == l10n::tr("Show queue"))
				tbpipe.show(url);
		}
		else tbpipe.clear(url);
		if(bottom.cbargs && qurl == url)
		{
			bool check {true};
			const auto size {com_args.the_number_of_options()};
			auto caption {com_args.caption()};
			const auto label_from_caption  {label_from_argset(caption)},
			           argset_from_caption {argset_without_label(caption)};
			auto &conf_argsets {conf.argsets};
			if(!label_from_caption.empty())
			{
				for(size_t n {0}; n < size; n++)
				{
					const auto item_text {com_args.text(n)}, item_label {label_from_argset(item_text)};
					if(argset_without_label(item_text) == argset_from_caption && label_from_caption != item_label)
					{
						caption = '[' + label_from_caption + "] " + argset_from_caption;
						com_args.caption(caption);
						com_args[argset_from_caption].text(caption);
						auto it {std::find(conf.argsets.begin(), conf.argsets.end(), item_text)};
						if(it != conf.argsets.end())
							*it = caption;
						if(conf.common_dl_options)
						{
							for(auto &pbot : bottoms)
							{
								auto &bot {*pbot.second};
								bot.argset = caption;
							}
						}
						else bottoms.current().argset = caption;
						btnerase.enable(true);
						check = false;
						break;
					}
				}
			}

			if(check)
			{
				const auto args {bottom.argset};
				auto idx {com_args.caption_index()};
				if(idx == -1)
				{
					com_args[argset_without_label(args)].text(args);
					com_args.option(size);
					if(size >= 10)
					{
						com_args.erase(0);
						conf.argsets.erase(conf.argsets.begin());
					}
					conf.argsets.push_back(args);
				}
				com_args.option(idx);
				if(conf.common_dl_options)
					bottoms.propagate_args_options(bottom);
			}
		}

		std::wstring cmd {L'\"' + conf.ytdlp_path.wstring() + L'\"'};

		if(conf.cb_aria)
		{
			cmd += L" --downloader aria2c";
			if(!conf.aria_options.empty())
			{
				cmd += L" --downloader-args aria2c:";
				if(conf.aria_options.front() == '\"' && conf.aria_options.back() == '\"')
					cmd += nana::to_wstring(conf.aria_options);
				else cmd += L'\"' + nana::to_wstring(conf.aria_options) + L'\"';
			}
		}

		if(bottom.is_ytlink || bottom.is_ytplaylist)
		{
			std::error_code ec;
			if(fs::exists(conf.ytdlp_path.parent_path() / "qjs.exe", ec))
				cmd += L" --js-runtimes quickjs";
		}

		if(conf.com_cookies)
			cmd += L" --cookies-from-browser " + com_cookies_options[conf.com_cookies] + nana::to_wstring(conf.cookie_options);
		else if(conf.cb_cookies && !conf.cookies_path.empty())
			cmd += L" --cookies \"" + conf.cookies_path.wstring() + L"\"";

		if(!bottom.using_custom_fmt())
		{
			if(bottom.audio_only())
				cmd += L" -f \"ba/b\"";
			else if(includes_video(bottom.mode) && bottom.max_height == best_available)
				cmd += L" -f \"bv*+ba/b\" -S \"res,fps\"";
			else if(includes_video(bottom.mode) && bottom.max_height)
			{
				const auto height = std::to_wstring(bottom.max_height);
				cmd += L" -f \"bv*[height<=" + height + L"]+ba/b[height<=" + height + L"]\"";
			}
			else if(bottom.use_strfmt)
			{
				if(bottom.fmt1.empty() && conf.pref_audio == 6)
				{
					auto it {std::find_if(bottom.vidinfo["formats"].begin(), bottom.vidinfo["formats"].end(), [&](const auto &el)
					{
						return el["format"].get<std::string>().rfind(nana::to_utf8(bottom.fmt2)) != -1;
					})};
					if(it != bottom.vidinfo["formats"].end())
					{
						std::string acodec, aext;
						auto &fmt {*it};
						if(fmt.contains("acodec") && fmt["acodec"] != nullptr)
							acodec = fmt["acodec"];
						if(fmt.contains("audio_ext") && fmt["audio_ext"] != nullptr)
							aext = fmt["audio_ext"];
						if(acodec == "opus" && aext != "opus")
							cmd += L" -x";
					}
				}
				else if(bottom.fmt2.find('+') != -1 || bottom.fmt2 == L"mergeall")
				{
					cmd += L" --audio-multistreams";
					if(!bottom.cbargs || bottom.argset.find("--embed-metadata") == -1)
						cmd += L" --embed-metadata";
				}
				if(!bottom.fmt1.empty() && conf.pref_video == 3)
					cmd += L" --remux-video mkv";

				cmd += L" -f " + bottom.strfmt;
			}
			else
			{
				if(bottom.is_ytlink && conf.cb_premium && conf.pref_res <= 4 && (conf.pref_vcodec != 0 && conf.pref_vcodec != 3 || conf.pref_video == 2))
				{
					if(bottom.is_ytchan || bottom.is_yttab || bottom.is_ytplaylist)
					{
						if(conf.pref_res == 4)
							cmd += L" -f \"bv*[format_note*=Premium]+ba / bv*+ba\"";
					}
					else
					{
						std::string fmtid_premium;
						const auto &formats {bottom.vidinfo["formats"]};
						for(auto &el : formats)
						{
							if(el.contains("format_note") && el["format_note"] != nullptr && el["format_note"] == "Premium")
							{
								fmtid_premium = el["format_id"];
								break;
							}
						}
						if(!fmtid_premium.empty())
						{
							int maxres {1080};
							if(conf.pref_res < 4)
							{
								for(auto &el : formats)
								{
									if(el.contains("height") && el["height"] != nullptr)
									{
										int height {el["height"]};
										if(height > maxres)
											maxres = height;
									}
								}
							}
							if(maxres == 1080 && !fmtid_premium.empty())
								cmd += L" -f " + nana::to_wstring(fmtid_premium) + L"+ba";
						}
					}
				}

				if(!bottom.container && conf.pref_video == 3 && bottom.vidinfo_contains("vcodec") && bottom.vidinfo["vcodec"] != "none")
					cmd += L" --remux-video mkv";

				std::wstring strpref {L" -S \""};
				if(conf.pref_res == com_res_options.size() - 1)
					strpref += L"res";
				else if(conf.pref_res && conf.pref_res < com_res_options.size())
					strpref += L"res:" + com_res_options[conf.pref_res];
				if(conf.pref_video && conf.pref_video != 3)
				{
					if(strpref.size() > 5)
						strpref += ',';
					strpref += L"vext:" + com_video_options[conf.pref_video];
				}
				if(conf.pref_audio)
				{
					if(strpref.size() > 5)
						strpref += ',';
					strpref += L"aext:" + com_audio_options[conf.pref_audio];
				}
				if(conf.pref_fps)
				{
					if(strpref.size() > 5)
						strpref += ',';
					strpref += L"fps";
				}
				if(conf.pref_vcodec)
				{
					if(strpref.size() > 5)
						strpref += ',';
					strpref += L"vcodec:" + com_vcodec_options[conf.pref_vcodec];
				}
				if(conf.pref_acodec)
				{
					if(strpref.size() > 5)
						strpref += ',';
					strpref += L"acodec:" + com_acodec_options[conf.pref_acodec];
				}
				if(strpref.size() > 5)
					cmd += strpref + L"\" ";
			}
		}

		if(cmd.back() != ' ')
			cmd.push_back(' ');

		const std::string argset = bottom.cbargs ? argset_without_label(bottom.argset) : "";
		const bool subtitles_only = bottom.mode == output_mode::subtitles ||
			(argset.find("--skip-download") != -1 && (argset.find("--write-subs") != -1 || argset.find("--write-auto-subs") != -1));
		const bool embed = bottom.cbsubs && includes_video(bottom.mode) && !subtitles_only;
		const bool custom_langs = argset.find("--sub-lang") != std::string::npos ||
			argset.find("--all-subs") != std::string::npos;
		const bool match_audio = (subtitles_only || bottom.save_subs || embed) &&
			bottom.match_audio_language() && !custom_langs;
		const bool copy_audio = bottom.mode == output_mode::original_audio && !subtitles_only &&
			argset.find("--audio-format") == std::string::npos;
		const bool companion = has_companion(bottom.mode) && !subtitles_only;
		if(includes_video(bottom.mode) && !subtitles_only && !bottom.use_strfmt && !bottom.using_custom_fmt() &&
			bottom.container && argset.find("--remux-video") == std::string::npos && argset.find("--recode-video") == std::string::npos)
		{
			const std::wstring ext = bottom.container == 1 ? L"mp4" : L"mkv";
			if(argset.find("--merge-output-format") == std::string::npos) cmd += L"--merge-output-format " + ext + L" ";
			cmd += L"--remux-video " + ext + L" ";
		}
		if(companion || copy_audio || match_audio)
			cmd += L"--plugin-dirs \"" + (appdir / "queue-tools").wstring() + L"\" ";
		if(companion)
			cmd += std::wstring(L"--use-postprocessor \"QueueCompanionAudio:when=after_move;kind=") +
				companion_kind(bottom.mode) + L";quality=" + mp3_quality(bottom.quality) + L"\" ";
		if(!subtitles_only && bottom.com_chap == 1 && argset.find("--embed-chapters") == -1)
			cmd += L"--embed-chapters ";
		if(embed && argset.find("--embed-subs") == -1)
			cmd += L"--embed-subs ";
		if(subtitles_only || bottom.save_subs || embed)
		{
			if(subtitles_only || bottom.save_subs)
				cmd += L"--write-subs ";
			cmd += L"--write-auto-subs ";
		}
		if(subtitles_only || bottom.save_subs || embed || argset.find("--embed-subs") != -1 ||
			argset.find("--write-subs") != -1 || argset.find("--write-auto-subs") != -1)
		{
			const auto &format = bottom.sub_format.empty() ? conf.sub_format : bottom.sub_format;
			if(format == "srt" || format == "vtt")
				cmd += L"--sub-format vtt/best --convert-subs " + nana::to_wstring(format) + L" ";
			else if(!format.empty())
				cmd += L"--sub-format " + nana::to_wstring(format) + L" ";
			if(match_audio)
			{
				// Suppress the engine's English default. The plugin chooses per resolved playlist entry.
				cmd += L"--sub-langs \"(?!)\" --use-postprocessor QueueAudioLanguage:when=video ";
			}
			else if(!custom_langs && !bottom.match_audio_language())
				cmd += L"--sub-langs " + nana::to_wstring(bottom.subtitle_languages()) + L" ";
		}
		if(!subtitles_only && bottom.mode != output_mode::wav && bottom.cbthumb && argset.find("--embed-thumbnail") == -1)
			cmd += L"--embed-thumbnail ";
		if(bottom.cbtime && argset.find("--no-mtime") == -1)
			cmd += L"--no-mtime ";
		if(bottom.cbkeyframes && argset.find("--force-keyframes-at-cuts") == -1)
			cmd += L"--force-keyframes-at-cuts ";
		if(!conf.ffmpeg_path.empty() && conf.ffmpeg_path != conf.ytdlp_path.parent_path())
		{
			if(argset.find("--ffmpeg-location") == -1 && use_ffmpeg_location)
			{
				if(conf.ffmpeg_path != L".\\")
					cmd += L"--ffmpeg-location \"" + conf.ffmpeg_path.wstring() + L"\" ";
			}
		}
		if(bottom.rate.find_first_of("123456789") != std::string::npos && argset.find("-r ") == -1)
			cmd += L"-r " + nana::to_wstring(bottom.rate) + (bottom.ratelim_unit ? L"M " : L"K ");
		if(copy_audio)
			cmd += L"--use-postprocessor QueueOriginalAudio ";
		else if(bottom.audio_only() && !subtitles_only)
		{
			cmd += L"-x ";
			if(argset.find("--audio-format") == -1)
			{
				cmd += L"--audio-format ";
				cmd += bottom.mode == output_mode::wav ? L"wav " : L"mp3 ";
			}
			if(bottom.mode == output_mode::mp3 && argset.find("--audio-quality") == -1)
				cmd += std::wstring(L"--audio-quality ") + mp3_quality(bottom.quality) + L" ";
		}
		if(!subtitles_only && bottom.com_chap == 2 && argset.find("--split-chapters") == -1)
			cmd += L"--split-chapters -o chapter:\"" + bottom.outpath.wstring() + L"\\%(title)s - %(section_number)s -%(section_title)s.%(ext)s\" ";
		if(bottom.cbargs && !argset.empty())
			cmd += nana::to_wstring(argset) + L" ";
		if(subtitles_only)
			cmd += L"--skip-download ";
		for(auto &section : bottom.sections)
		{
			auto arg
			{
				L"--download-sections *" + (section.first.empty() ? L"0" : section.first) + L'-' +
				(section.second.empty() || section.second == L"0" ? L"inf" : section.second) + L' '
			};
			cmd += arg;
		}

		if(bottom.is_ytlink || bottom.is_ytchan)
		{
			std::wstring mark, remove;
			if(conf.cb_sblock_mark && !conf.sblock_mark.empty())
			{
				if(conf.sblock_mark.front() == 0)
				{
					mark = L"all";
				}
				else if((sblock_cats_mark.size() - 1) / 2 < conf.sblock_mark.size())
				{
					mark = L"all";
					for(int n{1}; n < sblock_cats_mark.size(); n++)
					{
						if(std::find(conf.sblock_mark.begin(), conf.sblock_mark.end(), n) == conf.sblock_mark.end())
							mark += L",-" + sblock_cats_mark[n];
					}
				}
				else
				{
					for(auto idx : conf.sblock_mark)
						mark += sblock_cats_mark[idx] + L',';
					mark.pop_back();
				}
			}

			if(conf.cb_sblock_remove && !conf.sblock_remove.empty())
			{
				if(conf.sblock_remove.front() == 0)
				{
					remove = L"all";
				}
				else if((sblock_cats_remove.size() - 1) / 2 < conf.sblock_remove.size())
				{
					remove = L"all";
					for(int n {1}; n < sblock_cats_remove.size(); n++)
					{
						if(std::find(conf.sblock_remove.begin(), conf.sblock_remove.end(), n) == conf.sblock_remove.end())
							remove += L",-" + sblock_cats_remove[n];
					}
				}
				else
				{
					for(auto idx : conf.sblock_remove)
						remove += sblock_cats_remove[idx] + L',';
					remove.pop_back();
				}
			}

			if(!mark.empty() && argset.find("--sponsorblock-mark ") == -1)
				cmd += L"--sponsorblock-mark " + mark + L' ';
			if(!remove.empty() && argset.find("--sponsorblock-remove ") == -1)
				cmd += L"--sponsorblock-remove " + remove + L' ';
		}

		if(conf.cb_proxy && !conf.proxy.empty() && argset.find("--proxy ") == -1)
			cmd += L"--proxy " + conf.proxy + L' ';

		auto display_cmd {cmd};

		cmd += L"--encoding UTF-8 --progress-delta .8 ";
		const bool track_streams = !subtitles_only && !conf.cb_aria && argset.empty() && bottom.sections.empty();
		if(track_streams) cmd += transfer_progress::arguments;

		// Status stays on this job's pipe. No shell, window ID or URL callback.
		if(!bottom.is_ytplaylist && !bottom.is_scplaylist && !bottom.is_gen_playlist && !bottom.is_bcplaylist && !bottom.is_bcchan && !bottom.is_ytchan)
			cmd += L"--print before_dl:[ewp-downloading] --print after_video:[ewp-processing] "
				L"--no-quiet --progress ";
		fs::path tempfile;
		std::error_code temp_error;
		auto tempdir = fs::temp_directory_path(temp_error);
		wchar_t receipt[MAX_PATH] {};
		if(!temp_error && GetTempFileNameW(tempdir.c_str(), L"ytd", 0, receipt))
		{
			tempfile = receipt;
			if(companion)
				cmd += L"--print-to-file \"after_video:[%(requested_downloads.0.filepath)j,%(requested_downloads.0.requested_subtitles.:.filepath|null)j,%(requested_downloads.0.queue_audio_path)j]\" ";
			else if(!subtitles_only)
				cmd += L"--print-to-file \"after_move:[%(filepath)j,%(requested_subtitles.:.filepath|null)j]\" ";
			else if(match_audio)
				cmd += L"--print-to-file \"after_video:%(requested_downloads.0.requested_subtitles.:.filepath)j\" ";
			else
				cmd += L"--print-to-file \"after_video:%(requested_subtitles.:.filepath)j\" ";
			cmd += L"\"" + tempfile.wstring() + L"\" ";
		}
		const bool collection = bottom.is_ytplaylist || bottom.is_ytchan || bottom.is_bcplaylist ||
			bottom.is_scplaylist || bottom.is_gen_playlist || bottom.is_bcchan || bottom.is_yttab;
		const auto expected_files = collection ? bottom.playlist_selected() : 1;

		std::wstring cmd2;

		auto wstr {bottom.outpath.wstring()};
		if(wstr.find(' ') == -1)
			cmd2 += L" -P " + wstr;
		else cmd2 += L" -P \"" + wstr + L"\"";

		if((!bottom.cbargs || argset.find("-o ") == -1) && !conf.output_template.empty())
		{
			std::wstring folder;
			if(bottom.is_ytplaylist || bottom.is_gen_playlist)
			{
				if(conf.cb_playlist_folder)
					folder = L"%(playlist_title)s\\";
				if(!conf.playlist_indexing.empty())
				{
					if(conf.cb_zeropadding && bottom.playlist_selection.size() > 9)
					{
						auto pos {conf.playlist_indexing.find(L"%(playlist_index)d")};
						if(pos != -1)
						{
							auto str1 {conf.playlist_indexing.substr(0, pos)},
								str2 {conf.playlist_indexing.substr(pos + 18)},
								str_padval {std::to_wstring(std::to_string(bottom.playlist_selection.size()).size())},
								newstr {str1 + L"%(playlist_index)0" + str_padval + L'd' + str2};
							cmd2 += L" -o \"" + folder + newstr + conf.output_template + L'\"';
						}
					}
					else cmd2 += L" -o \"" + folder + conf.playlist_indexing + conf.output_template + L'\"';
				}
				else cmd2 += L" -o \"" + folder + conf.output_template + L'\"';
			}
			else if(bottom.is_bcplaylist || bottom.is_bcchan)
			{
				if(conf.cb_playlist_folder)
					folder = L"%(artist)s\\%(album)s\\";
				cmd2 += L" -o \"" + folder + conf.output_template_bandcamp + L'\"';
			}
			else if(bottom.is_ytchan)
			{
				if(conf.cb_playlist_folder)
					folder = L"%(playlist_title)s\\";
				cmd2 += L" -o \"" + folder + conf.output_template + L'\"';
			}
			else if(bottom.sections.size() > 1)
			{
				if(bottom.outfile.empty())
				{
					cmd2 += L" -o \"" + conf.output_template;
					if(cmd2.rfind(L".%(ext)s") == cmd2.size() - 8)
						cmd2.erase(cmd2.size() - 8);
				}
				else cmd2 += L" -o \"" + bottom.outfile.filename().wstring();
				cmd2 += L" - section %(section_start)d to %(section_end)d.%(ext)s\"";
			}
			else 
			{
				if(bottom.outfile.empty())
					cmd2 += L" -o \"" + conf.output_template + L'\"';
				else cmd2 += L" -o \"" + bottom.outfile.filename().wstring() + L".%(ext)s\"";
			}
		}
		if((bottom.is_ytplaylist || bottom.is_bcplaylist || bottom.is_scplaylist || bottom.is_gen_playlist) && !bottom.playsel_string.empty())
			cmd2 += L" -I " + bottom.playsel_string + L" --compat-options no-youtube-unavailable-videos";
		if(!bottom.playlist_source.url.empty())
			cmd2 += L" --no-playlist";
		cmd2 += L" \"" + url + L'\"';
		display_cmd += cmd2;
		cmd += cmd2;
		//display_cmd = cmd;

		if(tbpipe.current() == url)
			tbpipe.clear();

		if(bottom.queue_info_ready)
			queue_save_item(bottom, {item.text(1), item.text(2), "queued", "---",
				item.text(5), item.text(6), item.text(7), item.text(8)});

		bottom.dl_thread = std::thread([&, tempfile, display_cmd, cmd, url, expected_files, subtitles_only, companion, track_streams]
		{
			queue_access::worker access;
			auto ca {tbpipe.colored_area_access()};
			bool ca_change {false};
			if(outbox.current() == url)
			{
				SendMessage(hwnd, WM_COLORED_AREA_CLEAR, reinterpret_cast<WPARAM>(ca), 0);
				ca_change = true;
			}
			if(fs::exists(conf.ytdlp_path))
				tbpipe.append(url, L"[GUI] executing command line: " + display_cmd + L"\n\n");
			else tbpipe.append(url, L"ytdlp.exe not found: " + conf.ytdlp_path.wstring());
			auto p {ca_change ? ca->get(0) : nullptr};
			if(ca_change)
				p->count = 1;
			if(!fs::exists(conf.ytdlp_path))
			{
				if(ca_change)
					p->fgcolor = theme::is_dark() ? nana::color {"#f99"} : nana::color {"#832"};
				SendMessage(hwnd, WM_REFRESH, reinterpret_cast<WPARAM>(tbpipe.handle()), 0);
				bottom.finished = true;
				return;
			}
			if(ca_change)
				p->fgcolor = theme::is_dark() ? theme::path_link_fg : nana::color {"#569"};
			SendMessage(hwnd, WM_REFRESH, reinterpret_cast<WPARAM>(tbpipe.handle()), 0);
			ULONGLONG prev_val {0};
			bool playlist_progress {false};
			transfer_progress::tracker transfer;

			auto cb_progress = [&, url](ULONGLONG completed, ULONGLONG total, std::string text, int playlist_completed, int playlist_total)
			{
				if(transfer.prefix().empty() && text.find("Unknown B/s") != -1)
					return;

				std::string streta;
				auto pos_eta {text.find("ETA")};
				if(pos_eta != -1)
				{
					auto pos_start {pos_eta + 3};
					while(pos_start < text.size())
					{
						const auto c {text[pos_start]};
						if(c == ' ' || c == '\t' || c == ':')
							++pos_start;
						else break;
					}
					auto pos_end {pos_start};
					while(pos_end < text.size())
					{
						const auto c {text[pos_end]};
						if(c == ':' || isalnum(c))
							++pos_end;
						else break;
					}
					streta = text.substr(pos_start, pos_end - pos_start);
				}

				const bool current {url == qurl};

				if(playlist_total && !playlist_progress)
				{
					playlist_progress = true;
					bottom.prog_amount = playlist_total;
					if(current)
						prog.amount(playlist_total);
				}
				while(text.find_last_of("\r\n") != -1)
					text.pop_back();
				if(total != -1)
				{
					text = transfer.prefix() + text;
					auto strpct {transfer.prefix() + (std::stringstream {} << static_cast<double>(completed) / 10).str() + '%'};
					if(playlist_progress && working)
					{
						auto strprog {"[" + std::to_string(playlist_completed + 1) + "/" + std::to_string(playlist_total) + "] "};
						lbq.set_line_text(url, {"", "", strprog + strpct, "", "", "", "", ""});
						if(i_taskbar && bottoms.size() == 2)
							i_taskbar->SetProgressValue(hwnd, playlist_completed, playlist_total > 1 ? playlist_total - 1 : playlist_total);
					}
					else if(working)
					{
						lbq.set_line_text(url, {"", "", strpct, streta, "", "", "", ""});
						if(i_taskbar && bottoms.size() == 2)
							i_taskbar->SetProgressValue(hwnd, completed, total);
					}
				}
				if(completed < 1000 && total != -1)
				{
					if(playlist_progress)
						text = "[" + std::to_string(playlist_completed + 1) + " of " + std::to_string(playlist_total) + "]\t" + text;
					if(current)
					{
						SendMessage(hwnd, WM_PROGEX_CAPTION, reinterpret_cast<WPARAM>(&prog), reinterpret_cast<LPARAM>(&text));
					}
					bottom.progtext = text;
				}
				else
				{
					if(prev_val)
					{
						if(text == "[ExtractAudio]" || text.find("[Merger]") == 0 || text.find("[Fixup") == 0)
						{
							COPYDATASTRUCT cds;
							cds.dwData = YTDLP_POSTPROCESS;
							cds.cbData = url.size() * 2;
							cds.lpData = const_cast<std::wstring&>(url).data();
							SendMessageW(hwnd, WM_COPYDATA, NULL, reinterpret_cast<LPARAM>(&cds));
						}
						else if(total != -1)
						{
							auto pos {text.find_last_not_of(" \t")};
							if(text.size() > pos)
								text.erase(pos + 1);
							if(playlist_progress)
							{
								bottom.progval_shadow = completed;
								bottom.progval = playlist_completed + 1;
								auto strprog {"[" + std::to_string(playlist_completed + 1) + " of " + std::to_string(playlist_total) + "]\t"};
								bottom.progtext = strprog + text;
								if(current)
								{
									prog.shadow_progress(1000, completed);
									prog.value(playlist_completed + 1);
									SendMessage(hwnd, WM_PROGEX_CAPTION, reinterpret_cast<WPARAM>(&prog), reinterpret_cast<LPARAM>(&bottom.progtext));
								}
							}
							else 
							{
								if(current)
									SendMessage(hwnd, WM_PROGEX_CAPTION, reinterpret_cast<WPARAM>(&prog), reinterpret_cast<LPARAM>(&text));
								bottom.progtext = text;
							}
						}
					}
					if(total == -1)
					{
						if(text.find("[download]") == 0) return;
						else if(playlist_completed == -1 && playlist_total == -1) // aria2c fragmented download
						{
							SendMessage(hwnd, WM_PROGEX_CAPTION, reinterpret_cast<WPARAM>(&prog), reinterpret_cast<LPARAM>(&text));
							return;
						}
					}
				}
				if(playlist_progress)
				{
					if(current)
						prog.shadow_progress(1000, completed);
					bottom.progval_shadow = completed;
				}
				else if(completed <= 1000 && (completed > prog.value() || completed == 0 || prog.value() - completed > 50))
				{
					if(current)
						prog.value(completed);
					bottom.progval = completed;
				}
				prev_val = completed;
			};

			if(url == qurl)
			{
				prog.value(0);
				prog.caption("");
			}
			bottom.progval = 0;
			bottom.progtext = "";
			if(i_taskbar && lbq.item_count() == 1)
				i_taskbar->SetProgressState(hwnd, TBPF_NORMAL);
			lbq.set_line_text(url, {"", "", "started", "", "", "", "", ""});

			diagnostics::failure problem = diagnostics::unknown;
			auto cb_append = [url, this, &problem](std::string text, bool keyword)
			{
				if(keyword)
					outbox.set_keyword(text);
				else
				{
					if(text.find("ERROR:") != text.npos) problem = diagnostics::classify(text);
					outbox.append(url, text);
				}
			};
			auto progress_line = [&](std::string &line)
			{
				if(line == "[ewp-downloading]\n" || line == "[ewp-processing]\n")
				{
					COPYDATASTRUCT status {};
					status.dwData = line == "[ewp-downloading]\n" ? YTDLP_DOWNLOAD : YTDLP_POSTPROCESS;
					status.cbData = static_cast<DWORD>(url.size() * sizeof(wchar_t));
					status.lpData = const_cast<wchar_t *>(url.data());
					line.clear();
					SendMessageW(hwnd, WM_COPYDATA, 0, reinterpret_cast<LPARAM>(&status));
					return false;
				}
				if(!track_streams || !transfer.update(line)) return false;
				bottom.live_bytes = transfer.total();
				return true;
			};
			const auto res {util::run_piped_process(cmd, &working, cb_append, cb_progress, &graceful_exit,
				tempfile.filename().string(), progress_line)};
			bottom.received_procmsg = false;
			output_files::receipts outputs;
			if(!tempfile.empty())
			{
				std::ifstream input {tempfile, std::ios::binary};
				std::string line;
				while(std::getline(input, line))
				{
					if(!line.empty() && line.back() == '\r') line.pop_back();
					try { outputs.parse(line, subtitles_only, companion); }
					catch(const fs::filesystem_error &) { outputs.valid = false; }
				}
				outputs.valid = outputs.valid && input.eof() && !input.bad();
				input.close();
				std::error_code ec;
				fs::remove(tempfile, ec);
			}
			const bool verified = working && res != "failed" && outputs.valid && expected_files > 0 &&
				outputs.count == static_cast<size_t>(expected_files);
			bottom.received_outputs = std::move(outputs.files);
			if(verified)
			{
				bottom.received_size = outputs.bytes ? util::int_to_filesize(outputs.bytes, false) : "---";
				if(expected_files == 1 && !bottom.received_outputs.empty())
				{
					auto ext = [&](size_t n)
					{
						const auto &path = bottom.received_outputs.at(n).path;
						return path.has_extension() ? nana::to_utf8(path.extension().wstring().substr(1)) : std::string {};
					};
					bottom.received_format = ext(0);
					if(companion && bottom.received_outputs.size() > 1) bottom.received_format += " + " + ext(1);
				}
				const auto key = nana::to_utf8(url);
				if(!bottom.retain_result)
				{
					if(!queue_store().mark_done(key)) queue_write_failed = true;
				}
				else if(!queue_store().complete(key, bottom.received_outputs, bottom.received_size, bottom.received_format))
				{
					// Prefer a missing history entry over automatically offering a
					// completed URL as unfinished after a storage failure.
					queue_store().mark_done(key);
					queue_write_failed = true;
				}
			}
			if(working && res == "failed" && problem.code != diagnostics::unknown.code)
				tbpipe.append(url, std::string {"\n[GUI] "} + problem.hint + "\n");
			if(working && res != "failed" && !verified)
				tbpipe.append(url, "\n[GUI] Output files could not be confirmed. Keeping this item in the queue.\n");

			if(working && bottoms.index(url) > 0)
			{
				if(!verified)
				{
					auto progtext {prog.nana::progress::caption()};
					auto pos1 {progtext.find('[')};
					if(pos1 != -1)
					{
						auto pos2 {progtext.find(" of ")};
						if(pos2 != -1)
						{
							auto pos3 {progtext.find(']')};
							if(pos3 != -1 && pos1 < pos2 && pos2 < pos3)
							{
								auto strval {progtext.substr(++pos1, pos2 - pos1)};
								try { bottom.idx_error = std::stoi(strval); }
								catch(...) { }
							}
						}
					}
				}
				tbpipe.append(url, "\n[GUI] " + conf.ytdlp_path.filename().string() + " process has exited\n");
				if(tbpipe.current() == url)
				{
					ca = tbpipe.colored_area_access();
					p = ca->get(tbpipe.text_line_count() - 2);
					p->count = 1;
					p->fgcolor = theme::is_dark() ? theme::path_link_fg : nana::color {"#569"};
					SendMessage(hwnd, WM_REFRESH, reinterpret_cast<WPARAM>(tbpipe.handle()), 0);
				}
			}
			bottom.succeeded = verified;
			bottom.finished = true;
		});
	}
}


void GUI::add_url(std::wstring url, bool refresh, bool saveq, const size_t cat, bool restoring, const batch_options *options,
	const playlists::origin &source)
{
	using namespace nana;

	auto item {lbq.item_from_value(url)};

	if(item == lbq.empty_item || refresh)
	{
		if(refresh)
		{
			if(!bottoms.contains(url) || bottoms.at(url).started || bottoms.at(url).info_thread.joinable())
				return;
			bottoms.at(url).pending_start = false;
			bottoms.at(url).keep_completed = false;
			lbq.set_line_text(url, {"...", "...", "queued", "...", "...", "...", "...", "---"});
		}
		else SendMessage(hwnd, WM_LBQ_NEWITEM, cat, reinterpret_cast<LPARAM>(&url));

		auto &bottom {bottoms.add(url)};
		if(options)
		{
			bottom.outpath = options->folder;
			bottom.mode = options->mode;
			bottom.max_height = options->height;
			bottom.save_subs = options->save_subs;
			bottom.cbsubs = options->embed;
			bottom.container = options->container;
			bottom.quality = options->quality;
			// A previous row's custom arguments must not override a new batch's visible options.
			bottom.cbargs = false;
		}
		if(!refresh)
		{
			if(!restoring && !queue_store().reset(to_utf8(url)))
				queue_write_failed = true;
			if(options || !source.url.empty())
			{
				// Closing during inspection must not lose the chosen scope or options.
				bottom.playlist_source = source;
				queue_save_item(bottom, {"...", "...", "queued", "---", "", "", "", "---"});
			}
			if(saveq)
				queue_save();
			if(lbq.selected().empty() && (qurl.empty() || detailed || advanced))
			{
				SendMessage(hwnd, WM_LBQ_SELECT, reinterpret_cast<LPARAM>(&url), true);
			}
		}
		else
		{
			bottom.queue_info_ready = false;
			bottom.vidinfo.clear();
			bottom.playlist_info.clear();
		}

		bottom.working_info = true;
		const bool has_data {restoring && queue_store().has_data(to_utf8(url))};
		if(has_data)
			++loading_cached_items;

		bottom.info_thread = std::thread([&, url, has_data]
		{
			queue_access::worker access;
			total_info_threads++;
			bottom.info_thread_id = GetCurrentThreadId();

			auto take_slot = [&](unsigned limit)
			{
				while(bottom.working_info)
				{
					int active = active_info_threads.load();
					if(active < std::max(1u, limit))
					{
						if(!active_info_threads.compare_exchange_weak(active, active + 1)) continue;
						bottom.info_thread_active = true;
						return true;
					}
					queue_access::idle_wait idle;
					Sleep(100);
				}
				--total_info_threads;
				return false;
			};
			if(!take_slot(has_data ? number_of_processors : conf.max_data_threads))
			{
				if(has_data) --loading_cached_items;
				return;
			}

			bool restored {false};
			std::string inspected_status {"queued"};
			if(has_data)
			{
				try
				{
					const auto j = queue_store().read_data(to_utf8(url));
					const bool has_media = j.contains("vidinfo") || j.contains("playlist_info");
					const bool needs_inspection = !has_media && j.value("pending_inspection", false);
					if(!has_media && !needs_inspection && !j.value("history_only", false) && !(j.contains("columns") && j.at("columns").value("status", "") == "error"))
						throw std::invalid_argument {l10n::tr("Missing cached media information")};
					bottom.from_json(j);
					if(j.contains("columns"))
					{
						const auto &columns {j.at("columns")};
						auto website {columns.value("website", std::string {"---"})};
						auto media_title {bottom.media_title};
						if(conf.cb_display_custom_filenames && !bottom.outfile.empty())
							media_title = to_utf8(bottom.outfile.filename().wstring());
						else if(!is_utf8(media_title))
						{
							std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t> u16conv;
							auto u16str {u16conv.from_bytes(media_title)};
							std::wstring wstr(u16str.size(), L'\0');
							memcpy(&wstr.front(), &u16str.front(), wstr.size() * 2);
							std::wstring_convert<std::codecvt_utf8<wchar_t>> u8conv;
							media_title = u8conv.to_bytes(wstr);
						}
						if(media_title.empty())
							media_title = columns.value("title", std::string {l10n::tr("!!! failed to restore the media title !!!")});
						auto status {columns.value("status", std::string {"queued"})};
						if(!(status == "done" && bottom.keep_completed) && status != "skip" &&
							status != "error" && !status.starts_with("stopped"))
							status = "queued";
						if(needs_inspection && (status == "skip" || status.starts_with("stopped"))) inspected_status = status;
						auto eta {columns.value("eta", std::string {"---"})};
						auto format {columns.value("format", std::string {"---"})};
						auto format_note {columns.value("format_note", std::string {"---"})};
						auto ext {columns.value("ext", std::string {"---"})};
						auto fsize {columns.value("fsize", std::string {"---"})};
						lbq.set_line_text(url, {website, media_title, status, eta, format, format_note, ext, fsize}, false);
					}
					bottom.queue_info_ready = has_media;
					if(qurl == url)
						bottoms.show(url);
					restored = !needs_inspection;
				}
				catch(const std::exception &)
				{
					bottom.vidinfo.clear();
					bottom.playlist_info.clear();
				}
				--loading_cached_items;
				if(!restored)
				{
					// Cached jobs can be read in parallel. An interrupted inspection
					// needs a network slot under the user's yt-dlp process limit.
					bottom.info_thread_active = false;
					--active_info_threads;
					if(!take_slot(conf.max_data_threads)) return;
				}
			}
			if(!restored && bottoms.contains(url))
			{
				if(total_info_threads > active_info_threads)
					lbq.set_item_bg(url, ::widgets::theme::list_check_highlight_bg);
				std::wstring fmt_sort {' '}, strpref {L" -S \""}, cookies;
				if(conf.pref_res == com_res_options.size() - 1)
					strpref += L"res";
				else if(conf.pref_res && conf.pref_res < com_res_options.size())
					strpref += L"res:" + com_res_options[conf.pref_res];
				if(conf.pref_video)
				{
					if(strpref.size() > 5)
						strpref += ',';
					strpref += L"vext:" + com_video_options[conf.pref_video];
				}
				if(conf.pref_audio)
				{
					if(strpref.size() > 5)
						strpref += ',';
					strpref += L"aext:" + com_audio_options[conf.pref_audio];
				}
				if(conf.pref_fps)
				{
					if(strpref.size() > 5)
						strpref += ',';
					strpref += L"fps";
				}
				if(conf.pref_vcodec)
				{
					if(strpref.size() > 5)
						strpref += ',';
					strpref += L"vcodec:" + com_vcodec_options[conf.pref_vcodec];
				}
				if(conf.pref_acodec)
				{
					if(strpref.size() > 5)
						strpref += ',';
					strpref += L"acodec:" + com_acodec_options[conf.pref_acodec];
				}
				if(strpref.size() > 5)
					fmt_sort = strpref + L"\" ";

				if(conf.com_cookies)
					cookies = L" --cookies-from-browser " + com_cookies_options[conf.com_cookies] + nana::to_wstring(conf.cookie_options) + L" ";
				else if(conf.cb_cookies && !conf.cookies_path.empty())
					cookies = L" --cookies \"" + conf.cookies_path.wstring() + L"\" ";

				std::string media_info, media_website {"---"}, media_title, eta {"---"}, format_id {"---"}, format_note {"---"}, ext {"---"}, filesize {"---"};
				auto json_error = [&](const nlohmann::detail::exception &e)
				{
					media_title = l10n::tr("Can't parse the JSON data produced by yt-dlp! See output for details.");
					lbq.set_line_text(url, {"", "", "error", "", "", "", "", ""});
					outbox.caption(e.what() + std::string {"\n\n"} + media_info, url);
					if(outbox.current() == url)
					{
						auto ca {outbox.colored_area_access()};
						//ca->clear();
						SendMessage(hwnd, WM_COLORED_AREA_CLEAR, reinterpret_cast<WPARAM>(ca), 0);
						auto p {ca->get(0)};
						p->fgcolor = ::widgets::theme::is_dark() ? ::widgets::theme::path_link_fg : color {"#569"};
					}
					if(!queue_panel.visible() && overlay.visible())
					{
						outbox.widget::show();
						overlay.hide();
					}
				};

				if(bottom.is_ytlink && !bottom.is_ytchan || bottom.is_bcplaylist || bottom.is_scplaylist || bottom.is_gen_playlist)
				{
					std::error_code ec;
					std::wstring qjs;
					if(bottom.is_ytlink || bottom.is_ytplaylist)
						qjs = fs::exists(conf.ytdlp_path.parent_path() / "qjs.exe", ec) ? L"--js-runtimes quickjs " : L"";
					if(bottom.is_ytplaylist || bottom.is_bcplaylist || bottom.is_scplaylist || bottom.is_gen_playlist)
					{
						std::wstring flat {bottom.is_scplaylist ? L"" : L"--flat-playlist "};
						std::wstring compat_options {bottom.is_ytplaylist ? L" --compat-options no-youtube-unavailable-videos" : L""},
							cmd {L" --no-warnings " + qjs + cookies + flat + L"-J " + compat_options + L" \"" + url + L'\"'};
						if(conf.cb_proxy && !conf.proxy.empty())
							cmd = L" --proxy " + conf.proxy + cmd;
						bottom.cmdinfo = conf.ytdlp_path.filename().wstring() + cmd;
						media_info = util::run_piped_process(L'\"' + conf.ytdlp_path.wstring() + L'\"' + cmd, &bottom.working_info);
						if(bottoms.contains(url))
						{
							if(!bottom.working_info)
							{
								bottom.vidinfo.clear();
								bottom.playlist_info.clear();
								lbq.set_item_bg(url, ::widgets::theme::lbbg);
								total_info_threads--;
								active_info_threads--;
								bottom.info_thread_active = false;
								return;
							}
							bool incomplete_data_received {false};
							if(media_info.starts_with("ERROR: Incomplete data received"))
							{
								auto pos {media_info.find('{')};
								if(pos != -1)
								{
									media_info.erase(0, pos);
									incomplete_data_received = true;
								}
							}
							else if(media_info.starts_with("ERROR: "))
							{
								auto pos {media_info.find('{')};
								if(pos != -1)
									media_info.erase(pos);
							}
							if(!media_info.empty() && media_info.front() == '{')
							{
								try { bottom.playlist_info = nlohmann::json::parse(media_info); }
								catch(nlohmann::detail::exception e)
								{
									bottom.playlist_info.clear();
									if(bottoms.contains(url))
										json_error(e);
								}
								if(!bottom.playlist_info.empty())
								{
									if(incomplete_data_received)
									{
										auto it {bottom.playlist_info["entries"].end()};
										bottom.playlist_info["entries"].erase(--it);
									}
									const auto &jpl {bottom.playlist_info["entries"]};
									if(jpl.size() == 0)
									{
										lbq.set_line_text(url, {"---", l10n::tr("error: playlist with zero entries!"), "---", "---", "---", "---", "---"});
										bottom.vidinfo.clear();
										bottom.playlist_info.clear();
										lbq.set_item_bg(url, ::widgets::theme::lbbg);
										total_info_threads--;
										active_info_threads--;
										return;
									}
									std::string URL {jpl[0]["url"]};
									cmd = L" --no-warnings -j " + qjs + cookies + fmt_sort + to_wstring(URL);
									media_info = {util::run_piped_process(L'\"' + conf.ytdlp_path.wstring() + L'\"' + cmd, &bottom.working_info)};
									if(!bottom.working_info)
									{
										bottom.vidinfo.clear();
										bottom.playlist_info.clear();
										lbq.set_item_bg(url, ::widgets::theme::lbbg);
										total_info_threads--;
										active_info_threads--;
										return;
									}
									if(!media_info.empty() && media_info.front() == '{')
									{
										try { bottom.vidinfo = nlohmann::json::parse(media_info); }
										catch(nlohmann::detail::exception e)
										{
											bottom.vidinfo.clear();
											if(bottoms.contains(url))
												json_error(e);
										}
										if(!bottom.vidinfo.empty() && qurl == url)
											show_btnfmt(true);
									}
									else bottom.playlist_vid_cmdinfo = conf.ytdlp_path.filename().wstring() + cmd;
								}
							}
						}
					}
					else // YouTube video
					{
						std::wstring cmd {L" --no-warnings --no-playlist -j " + qjs + cookies + (conf.output_template.empty() ? L"" : L"-o \"" +
							conf.output_template + L'\"') + fmt_sort + L'\"' + url + L'\"'};
						if(conf.cb_proxy && !conf.proxy.empty())
							cmd = L" --proxy " + conf.proxy + cmd;
						bottom.cmdinfo = conf.ytdlp_path.filename().wstring() + cmd;
						media_info = util::run_piped_process(L'\"' + conf.ytdlp_path.wstring() + L'\"' + cmd, &bottom.working_info);
						if(bottoms.contains(url))
						{
							if(!bottom.working_info)
							{
								bottom.vidinfo.clear();
								bottom.playlist_info.clear();
								lbq.set_item_bg(url, ::widgets::theme::lbbg);
								total_info_threads--;
								active_info_threads--;
								bottom.info_thread_active = false;
								return;
							}
							if(media_info.find("ERROR:") == 0)
							{
								auto pos {media_info.find("This live event will begin in ")};
								if(pos != -1)
								{
									auto strtime {media_info.substr(pos + 30, media_info.rfind('.') - pos - 30)};
									bottom.queue_info_ready = true;
									lbq.set_line_text(url, {"youtube.com", "[live event scheduled to begin in " + strtime + ']', "---", "---", "---", "---", "---"});
									bottom.vidinfo.clear();
									save_queue = true;
									lbq.set_item_bg(url, ::widgets::theme::lbbg);
									total_info_threads--;
									active_info_threads--;
									bottom.info_thread_active = false;
									if(!g_exiting && bottom.working_info && bottom.info_thread.joinable())
										bottom.info_thread.detach();
									return;
								}
							}
							auto pos {media_info.rfind('}')};
							if(pos != -1)
								media_info.erase(pos + 1);
							if(bottom.working_info)
							{
								auto pos {media_info.find("{\"id\":")};
								if(pos != -1)
								{
									media_info.erase(0, pos);
									try { bottom.vidinfo = nlohmann::json::parse(media_info); }
									catch(nlohmann::detail::exception e)
									{
										bottom.vidinfo.clear();
										if(bottoms.contains(url))
											json_error(e);
									}
								}
							}
						}
					}
				}
				else if(bottom.is_ytchan || bottom.is_bcchan)
				{
					std::wstring cmd {L" --no-warnings --flat-playlist -I :0 -J " + cookies + L"\"" + url + L'\"'};
					if(bottom.is_ytplaylist)
						cmd = L" --no-warnings --flat-playlist -J " + cookies + L"\"" + url + L'\"';
					if(conf.cb_proxy && !conf.proxy.empty())
						cmd += L" --proxy " + conf.proxy + cmd;
					bottom.cmdinfo = conf.ytdlp_path.filename().wstring() + cmd;
					media_info = util::run_piped_process(L'\"' + conf.ytdlp_path.wstring() + L'\"' + cmd, &bottom.working_info);
					if(bottoms.contains(url))
					{
						if(!bottom.working_info)
						{
							bottom.vidinfo.clear();
							bottom.playlist_info.clear();
							lbq.set_item_bg(url, ::widgets::theme::lbbg);
							total_info_threads--;
							active_info_threads--;
							bottom.info_thread_active = false;
							return;
						}
						try { bottom.playlist_info = nlohmann::json::parse(media_info); }
						catch(nlohmann::detail::exception e)
						{
							bottom.playlist_info.clear();
							if(bottoms.contains(url))
								json_error(e);
						}
						if(!bottom.playlist_info.empty())
						{
							std::string tab {bottom.is_bcchan ? "[user page] " : "[whole channel] "};
							std::vector<std::string> tabs {"videos", "featured", "playlists", "shorts", "streams", "community", "podcasts"};
							if(bottom.is_ytchan)
								for(const auto &t : tabs)
									if(url.rfind(L"/" + to_wstring(t)) == url.size() - t.size() - 1)
									{
										tab = "[channel tab] ";
										if(t == "videos" || t == "shorts" || t == "streams" || t == "podcasts")
											bottom.is_yttab = true;
										break;
									}
							auto media_title {bottom.playlist_info["title"].get<std::string>()};
							bottom.media_title = media_title;

							if(!is_utf8(media_title))
							{
								std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t> u16conv;
								auto u16str {u16conv.from_bytes(media_title)};
								std::wstring wstr(u16str.size(), L'\0');
								memcpy(&wstr.front(), &u16str.front(), wstr.size() * 2);
								std::wstring_convert<std::codecvt_utf8<wchar_t>> u8conv;
								media_title = u8conv.to_bytes(wstr);
							}

							if(bottom.is_ytplaylist || bottom.is_gen_playlist)
							{
								std::string URL {bottom.playlist_info["entries"][0]["url"]};
								cmd = L" --no-warnings -j " + cookies + fmt_sort + to_wstring(URL);
								media_info = {util::run_piped_process(L'\"' + conf.ytdlp_path.wstring() + L'\"' + cmd, &bottom.working_info)};
								if(!bottom.working_info)
								{
									bottom.vidinfo.clear();
									bottom.playlist_info.clear();
									lbq.set_item_bg(url, ::widgets::theme::lbbg);
									total_info_threads--;
									active_info_threads--;
									bottom.info_thread_active = false;
									return;
								}
								if(!media_info.empty() && media_info.front() == '{')
								{
									try { bottom.vidinfo = nlohmann::json::parse(media_info); }
									catch(nlohmann::detail::exception e)
									{
										bottom.vidinfo.clear();
										if(bottoms.contains(url))
											json_error(e);
									}
									if(!bottom.vidinfo.empty() && qurl == url)
										show_btnfmt(true);
								}
								else bottom.playlist_vid_cmdinfo = conf.ytdlp_path.filename().wstring() + cmd;
							}
							else
							{
								bottom.queue_info_ready = true;
								lbq.set_line_text(url, {bottom.is_bcchan ? "bandcamp.com" : "youtube.com", tab + media_title, "", "---", "---", "---", "---", "---"});
								bottom.vidinfo.clear();
								if(vidsel_item.m && lbq.item_from_value(url).selected())
								{
									auto &m {*vidsel_item.m};
									for(int n {0}; n < m.size(); n++)
									{
										m.enabled(n, true);
										if(m.text(n) == l10n::tr("Select formats") && !bottom.btnfmt_visible())
											m.erase(n--);
									}
									SendMessage(hwnd, WM_REFRESH, reinterpret_cast<WPARAM>(m.handle()), 0);
									vidsel_item.m = nullptr;
								}

								save_queue = true;
								lbq.set_item_bg(url, ::widgets::theme::lbbg);
								total_info_threads--;
								active_info_threads--;
								bottom.info_thread_active = false;
								if(!g_exiting && bottom.working_info && bottom.info_thread.joinable())
									bottom.info_thread.detach();
								return;
							}
						}
					}
				}
				else // not YouTube
				{
					std::wstring fsize_approx;
					if(manifest_sizes)
						fsize_approx = L" --compat-options manifest-filesize-approx";
					std::wstring cmd {L" --no-warnings" + cookies + fsize_approx + L" -J --flat-playlist " + 
						(conf.output_template.empty() ? L"" : L"-o \"" + conf.output_template + L'\"') + fmt_sort + L'\"' + url + L'\"'};
					if(conf.cb_proxy && !conf.proxy.empty())
						cmd = L" --proxy " + conf.proxy + cmd;
					bottom.cmdinfo = conf.ytdlp_path.filename().wstring() + cmd;
					media_info = util::run_piped_process(L'\"' + conf.ytdlp_path.wstring() + L'\"' + cmd, &bottom.working_info);
					if(!bottom.working_info)
					{
						bottom.vidinfo.clear();
						bottom.playlist_info.clear();
						if(!g_exiting)
							lbq.set_item_bg(url, ::widgets::theme::lbbg);
						total_info_threads--;
						active_info_threads--;
						bottom.info_thread_active = false;
						return;
					}
					auto pos {media_info.rfind('}')};
					if(pos != -1)
						media_info.erase(pos + 1);
					if(bottom.working_info)
					{
						auto pos {media_info.find('{')};
						if(pos != -1)
						{
							media_info.erase(0, pos);
							try { bottom.vidinfo = nlohmann::json::parse(media_info); }
							catch(nlohmann::detail::exception e)
							{
								bottom.vidinfo.clear();
								if(bottoms.contains(url))
									json_error(e);
							}
							if(!bottom.vidinfo.empty() && bottom.vidinfo_contains("_type"))
							{
								if(bottom.vidinfo["_type"] == "playlist")
								{
									bottom.is_gen_playlist = true;
									bottom.playlist_info = std::move(bottom.vidinfo);
									const auto &jpl {bottom.playlist_info["entries"]};
									if(jpl.size() == 0)
									{
										lbq.set_line_text(url, {"---", l10n::tr("error: playlist with zero entries!"), "---", "---", "---", "---", "---"});
										bottom.vidinfo.clear();
										bottom.playlist_info.clear();
										lbq.set_item_bg(url, ::widgets::theme::lbbg);
										total_info_threads--;
										active_info_threads--;
										return;
									}
									std::string URL {jpl[0]["url"]};
									cmd = L" --no-warnings -j "+ cookies + fmt_sort + to_wstring(URL);
									media_info = {util::run_piped_process(L'\"' + conf.ytdlp_path.wstring() + L'\"' + cmd, &bottom.working_info)};
									if(!bottom.working_info)
									{
										bottom.vidinfo.clear();
										bottom.playlist_info.clear();
										lbq.set_item_bg(url, ::widgets::theme::lbbg);
										total_info_threads--;
										active_info_threads--;
										return;
									}
									if(!media_info.empty() && media_info.front() == '{')
									{
										try { bottom.vidinfo = nlohmann::json::parse(media_info); }
										catch(nlohmann::detail::exception e)
										{
											bottom.vidinfo.clear();
											if(bottoms.contains(url))
												json_error(e);
										}
										if(!bottom.vidinfo.empty() && qurl == url)
											show_btnfmt(true);
									}
									else bottom.playlist_vid_cmdinfo = conf.ytdlp_path.filename().wstring() + cmd;
								}
							}
						}
					}
				}
				if(!g_exiting && bottom.working_info && bottoms.contains(url))
				{
					if(!media_info.empty())
					{
						if(media_info[0] == '{')
						{
							if(bottom.is_ytplaylist || bottom.is_bcplaylist || bottom.is_scplaylist || bottom.is_gen_playlist)
							{
								if(!bottom.playlist_info.empty())
								{
									auto playlist_size {bottom.playlist_info["entries"].size()};
									if(bottom.playsel_string.size())
										bottom.apply_playsel_string();
									else bottom.playlist_selection.assign(playlist_size, true);
									if(bottom.is_bcplaylist)
										media_website = "bandcamp.com";
									else media_website = bottom.playlist_info["webpage_url_domain"];
									if(bottom.is_yttab)
										media_title = "[channel tab] " + bottom.playlist_info["title"].get<std::string>();
									else 
									{
										if(bottom.playlist_info.contains("title"))
											media_title = "[playlist] " + bottom.playlist_info["title"].get<std::string>();
										else if(bottom.playlist_info.contains("id"))
											media_title = "[playlist] " + bottom.playlist_info["id"].get<std::string>();
										else media_title = to_utf8(url);
									}
									if(vidsel_item.m && lbq.item_from_value(url).selected())
									{
										auto &m {*vidsel_item.m};
										auto pos {vidsel_item.pos};
										auto str {std::to_string(playlist_size)};
										if(bottom.playsel_string.empty())
											m.text(pos, (bottom.is_ytplaylist ? l10n::tr("Select videos (") : l10n::tr("Select songs (")) + str + '/' + str + ")");
										else m.text(pos, (bottom.is_ytplaylist ? l10n::tr("Select videos (") : l10n::tr("Select songs (")) + std::to_string(bottom.playlist_selected()) + '/' + str + ")");
										m.enabled(pos, true);
										m.enabled(pos + 1, true);
										m.enabled(pos + 2, true);
										m.enabled(pos + 3, true);
										SendMessage(hwnd, WM_REFRESH, reinterpret_cast<WPARAM>(m.handle()), 0);
										vidsel_item.m = nullptr;
									}
									for(const auto &entry : bottom.playlist_info["entries"])
									{
										if(entry.contains("id") && entry["id"] != nullptr)
											outbox.set_keyword(entry["id"].get<std::string>() + ':', "id");
									}
								}
							}
							else if(!bottom.vidinfo.empty())
							{
								if(bottom.is_bclink)
									media_website = "bandcamp.com";
								else if(bottom.vidinfo_contains("webpage_url_domain"))
									media_website = bottom.vidinfo["webpage_url_domain"];
								if(bottom.vidinfo_contains("title"))
									media_title = bottom.vidinfo["title"];
								if(bottom.vidinfo_contains("is_live") && bottom.vidinfo["is_live"] ||
									bottom.vidinfo_contains("live_status") && bottom.vidinfo["live_status"] == "is_live")
									media_title = "[live] " + media_title;
								if(bottom.vidinfo_contains("format_id"))
									format_id = bottom.vidinfo["format_id"];
								if(bottom.vidinfo_contains("resolution"))
									format_note = bottom.vidinfo["resolution"];
								else if(bottom.vidinfo_contains("format_note"))
									format_note = bottom.vidinfo["format_note"];
								if(bottom.vidinfo_contains("ext"))
									ext = bottom.vidinfo["ext"];
								if(bottom.vidinfo_contains("filesize") && bottom.vidinfo["filesize"].is_number())
								{
									auto fsize {bottom.vidinfo["filesize"].get<std::uint64_t>()};
									filesize = util::int_to_filesize(fsize, false);
								}
								else if(bottom.vidinfo_contains("filesize_approx") && bottom.vidinfo["filesize_approx"].is_number())
								{
									auto fsize {bottom.vidinfo["filesize_approx"].get<std::uint64_t>()};
									if(bottom.vidinfo_contains("requested_formats"))
									{
										auto &reqfmt {bottom.vidinfo["requested_formats"]};
										if(reqfmt.size() == 2)
										{
											if(reqfmt[0].contains("filesize") && reqfmt[1].contains("filesize"))
												filesize = '~' + util::int_to_filesize(fsize, false);
											else filesize = "---";
										}
									}
									else filesize = '~' + util::int_to_filesize(fsize, false);
								}

								if(!bottom.vidinfo.empty() && qurl == url)
									show_btnfmt(true);
							}
							bottom.media_title = media_title;
							if(!is_utf8(media_title))
							{
								std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t> u16conv;
								auto u16str {u16conv.from_bytes(media_title)};
								std::wstring wstr(u16str.size(), L'\0');
								memcpy(&wstr.front(), &u16str.front(), wstr.size() * 2);
								std::wstring_convert<std::codecvt_utf8<wchar_t>> u8conv;
								media_title = u8conv.to_bytes(wstr);
							}

							if(!g_exiting)
							{
								queue_save_item(bottom, {media_website, media_title, inspected_status, eta, format_id, format_note, ext, filesize});
								bottom.queue_info_ready = !bottom.vidinfo.empty() || !bottom.playlist_info.empty();
								lbq.set_line_text(url, {media_website, media_title, "", eta, format_id, format_note, ext, filesize});

								if(bottom.vidinfo_contains("id"))
								{
									std::string idstr {bottom.vidinfo["id"]};
									outbox.set_keyword(idstr + ':', "id");
								}
							}
						}
						else
						{
							const auto problem = diagnostics::classify(media_info);
							bottom.media_title.clear();
							lbq.set_line_text(url, {" ", l10n::tr(problem.hint), "error", " ", " ", " ", " ", " "});

							auto cmdline {bottom.playlist_vid_cmdinfo.empty() ? to_utf8(bottom.cmdinfo) : to_utf8(bottom.playlist_vid_cmdinfo)};
							outbox.caption(std::string {"[GUI] "} + problem.hint + "\n" + cmdline + "\n\n" + media_info + "\n", url);
							if(outbox.current() == url)
							{
								auto ca {outbox.colored_area_access()};
								//ca->clear();
								SendMessage(hwnd, WM_COLORED_AREA_CLEAR, reinterpret_cast<WPARAM>(ca), 0);
								auto p {ca->get(0)};
								p->fgcolor = ::widgets::theme::is_dark() ? ::widgets::theme::path_link_fg : color {"#569"};
							}
							if(!queue_panel.visible() && overlay.visible())
							{
								outbox.widget::show();
								overlay.hide();
							}
							if(vidsel_item.m && lbq.item_from_value(url).selected())
							{
								auto &m {*vidsel_item.m};
								for(int n {0}; n < m.size(); n++)
								{
									if(!m.enabled(n))
										m.erase(n--);
								}
								for(int n {0}; n < m.size(); n++)
								{
									if(m.text(n).empty() && n < m.size() - 1 && m.text(n + 1).empty())
									{
										m.erase(n);
										break;
									}
								}
								SendMessage(hwnd, WM_REFRESH, reinterpret_cast<WPARAM>(m.handle()), 0);
								vidsel_item.m = nullptr;
							}
						}
					}
					else if(bottom.working_info && bottom.info_thread.joinable())
					{
						if(conf.ytdlp_path.empty() || !fs::exists(conf.ytdlp_path))
							lbq.set_line_text(url, {"", l10n::tr("can't get data for URL, yt-dlp.exe missing!"), "", "", "", "", "", " "});
						else lbq.set_line_text(url, {"", l10n::tr("yt-dlp did not provide any data for this URL!"), "", "", "", "", "", " "});
					}
				}
				if(!g_exiting)
				{
					auto item {lbq.item_from_value(url)};
					if(vidsel_item.m && item != lbq.empty_item && item.selected())
					{
						const auto &vidinfo {bottom.vidinfo};
						auto &m {*vidsel_item.m};
						for(int n {0}; n < m.size(); n++)
						{
							m.enabled(n, true);
							if(m.text(n) == l10n::tr("Select formats") && !bottom.btnfmt_visible())
								m.erase(n--);
							if(m.text(n) == l10n::tr("Select subtitles"))
							{
								if(!vidinfo.empty() && vidinfo.contains("subtitles") && vidinfo.at("subtitles").is_object())
								{
									try
									{
										const auto &jsubs {vidinfo.at("subtitles")};
										int subcount {0};
										for(auto it {jsubs.begin()}; it != jsubs.end(); it++)
											if(it.key() != "live_chat" && it->is_array() && it->size() && it->front().contains("name"))
												subcount++;
										m.text(n, l10n::tr("Select subtitles (0/") + std::to_string(subcount) + ')');
									}
									catch(...) {};
								}
								else (m.text(n, l10n::tr("Select subtitles (0/0)")));
							}
						}
						SendMessage(hwnd, WM_REFRESH, reinterpret_cast<WPARAM>(m.handle()), 0);
						vidsel_item.m = nullptr;
					}
				}
			}
			// Restored history and held failures intentionally have no media cache.
			// Only a fresh inspection can turn a row into a new failure.
			if(!restored && !g_exiting && bottom.working_info && !bottom.queue_info_ready)
			{
				lbq.set_line_text(url, {"", "", "error", "---", "", "", "", "---"}, false);
				auto item {lbq.item_from_value(url)};
				if(item != lbq.empty_item)
					queue_save_item(bottom, {item.text(1), item.text(2), "error", "---", "", "", "", "---"}, true);
			}
			if(--active_info_threads == 0)
			{
				save_queue = true;
				if(!items_initialized)
				{
					if(!g_exiting)
					{
						SendMessage(hwnd, WM_LBQ_SKIP, 0, 0);
						lbq.auto_draw(true);
					}
					items_initialized = true;
				}
			}
			if(!g_exiting)
			{
				auto item {lbq.item_from_value(url)};
				if(item != lbq.empty_item)
				{
					lbq.set_item_bg(url, ::widgets::theme::lbbg);
				}
			}
			total_info_threads--;
			bottom.info_thread_active = false;
			if(!g_exiting && bottom.working_info && bottom.info_thread.joinable())
			{
				bottom.info_thread.detach();
			}
		});
	}
}


bool GUI::apply_theme(bool dark)
{
	using widgets::theme;

	if(dark) 
	{
		if(conf.cb_custom_dark_theme)
		{
			conf.theme_dark.contrast(conf.contrast, true);
			theme::make_dark(conf.theme_dark);
		}
		else
		{
			theme_t def {true};
			def.contrast(conf.contrast, true);
			theme::make_dark(def);
		}
	}
	else 
	{
		if(conf.cb_custom_light_theme)
		{
			conf.theme_light.contrast(conf.contrast, false);
			theme::make_light(conf.theme_light);
		}
		else
		{
			theme_t def;
			def.contrast(conf.contrast, false);
			theme::make_light(def);
		}
	}

	const auto &text {outbox.current_buffer()};
	if(!text.empty())
	{
		auto ca {outbox.colored_area_access()};
		ca->clear();
		auto p {ca->get(0)};
		if(text.starts_with("[GUI]"))
		{
			p->count = 1;
			p->fgcolor = theme::is_dark() ? theme::path_link_fg : nana::color {"#569"};
		}
		if(text.rfind("[GUI] ") != 0)
		{
			p = ca->get(outbox.text_line_count() - 2);
			p->count = 1;
			if(text.rfind("WM_CLOSE") == -1)
				p->fgcolor = widgets::theme::is_dark() ? widgets::theme::path_link_fg : nana::color {"#569"};
			else p->fgcolor = widgets::theme::is_dark() ? nana::color {"#f99"} : nana::color {"#832"};
		}
		nana::API::refresh_window(outbox);
	}

	bgcolor(theme::fmbg);
	refresh_widgets();
	lbq.refresh_theme();
	style_queue();

	return false; // don't refresh widgets a second time, already done once in this function
}


void GUI::show_queue(bool freeze_redraw)
{
	if(freeze_redraw)
		SendMessage(hwnd, WM_SETREDRAW, FALSE, 0);
	const auto px {nana::API::screen_dpi(true) >= 144};
	change_field_attr("Bottom", "weight", 298 - 240 * expcol.collapsed() - px);
	auto &plc {get_place()};
	btnq.caption(l10n::tr("Show output"));
	plc.field_display("Bottom", advanced);
	plc.field_display("prog", false);
	plc.field_display("separator", true);
	plc.collocate();
	outbox.highlight(false);
	outbox.hide();
	overlay.hide();
	queue_panel.show();
	if(freeze_redraw)
		SendMessage(hwnd, WM_SETREDRAW, TRUE, 0);
	SendMessage(hwnd, WM_REFRESH, reinterpret_cast<WPARAM>(handle()), 0);
}


void GUI::show_output()
{
	SendMessage(hwnd, WM_SETREDRAW, FALSE, 0);
	change_field_attr("Bottom", "weight", 325 - 240 * expcol.collapsed());
	btnq.caption(l10n::tr("Show queue"));
	auto &curbot {bottoms.current()};
	auto &plc {get_place()};
	plc.field_display("Bottom", true);
	plc.field_display("prog", true);
	plc.field_display("separator", false);
	plc.collocate();
	queue_panel.hide();
	outbox.show(curbot.url);
	outbox.highlight(conf.kwhilite);
	outbox.enable_caret();
	SendMessage(hwnd, WM_SETREDRAW, TRUE, 0);
}


static std::string release_headers(const std::string &token)
{
	if(token.empty() || token.find_first_of("\r\n") != token.npos) return {};
	return "Authorization: token " + token;
}

void GUI::get_latest_ffmpeg(nana::window parent_for_msgbox)
{
	using json = nlohmann::json;

	const auto strtoken = release_headers(session_github_token);
	thr_releases_ffmpeg = std::thread {[=]
	{
		std::string jtext;
		if(win7)
			jtext = util::get_inet_res("https://api.github.com/repos/kusaanko/FFmpeg-Auto-Build/releases/latest", &inet_error, false, strtoken);
		else jtext = util::get_inet_res("https://api.github.com/repos/yt-dlp/FFmpeg-Builds/releases/latest", &inet_error, false, strtoken);
		if(!jtext.empty())
		{
			json json_ffmpeg;
			try { json_ffmpeg = json::parse(jtext); }
			catch(nlohmann::detail::exception e)
			{
				tmsg_parent = parent_for_msgbox;
				tmsg_title = l10n::tr("EwP Media Queue error");
				std::string str;
				if(jtext.size() > 600)
				{
					jtext.erase(600);
					str = l10n::tr(" (showing the first 600 characters)");
				}
				tmsg_text = l10n::tr("Got an unexpected response when checking GitHub for a new FFmpeg version") + str + ":\n\n" + jtext +
					l10n::tr("\n\nError from the JSON parser:\n\n") + e.what();
				if(thr_releases_ffmpeg.joinable())
					thr_releases_ffmpeg.detach();
				return;
			}
			if(!json_ffmpeg.empty() && json_ffmpeg.contains("assets"))
			{
				url_latest_ffmpeg.clear();
				for(auto &el : json_ffmpeg["assets"])
				{
					const auto asset = engine::tool_asset(el, win7 ? "kusaanko/FFmpeg-Auto-Build" : "yt-dlp/FFmpeg-Builds");
					if(!asset) continue;
					std::string url = "https://github.com" + asset->path;
					if(win7 && url.contains(X64 ? "/win64_win64_" : "/win32_win32_") || 
						url.contains(X64 ? "ffmpeg-master-latest-win64-gpl.zip" : "ffmpeg-master-latest-win32-gpl.zip") ||
						url.contains(X64 ? "win64-gpl.zip" : "win32-gpl.zip"))
					{
						url_latest_ffmpeg = url;
						ffmpeg_asset = *asset;
						size_latest_ffmpeg = asset->bytes;
						std::string date {json_ffmpeg["published_at"]};
						ver_ffmpeg_latest.year = stoi(date.substr(0, 4));
						ver_ffmpeg_latest.month = stoi(date.substr(5, 2));
						ver_ffmpeg_latest.day = stoi(date.substr(8, 2));
						break;
					}
				}
			}
		}
		if(thr_releases_ffmpeg.joinable())
			thr_releases_ffmpeg.detach();
	}};
}


void GUI::get_latest_deno(nana::window parent_for_msgbox)
{
	const auto strtoken = release_headers(session_github_token);
	thr_releases_deno = std::thread {[parent_for_msgbox, this, strtoken]
	{
		using json = nlohmann::json;
		auto jtext {util::get_inet_res("https://api.github.com/repos/denoland/deno/releases/latest", &inet_error, false, strtoken)};
		if(!jtext.empty())
		{
			json jrel;
			try { jrel = json::parse(jtext); }
			catch(nlohmann::detail::exception e)
			{
				tmsg_parent = parent_for_msgbox;
				tmsg_title = l10n::tr("EwP Media Queue JSON error");
				std::string str;
				if(jtext.size() > 600)
					str = l10n::tr(" (showing the first 600 characters)");
				tmsg_text = l10n::tr("Got an unexpected response when checking GitHub for a new Deno version") + str + ":\n\n" + jtext.substr(0, 600) +
					l10n::tr("\n\nError from the JSON parser:\n\n") + e.what();
				if(thr_releases_deno.joinable())
					thr_releases_deno.detach();
				return;
			}
			if(!jrel.empty() && jrel.contains("assets"))
			{
				url_latest_deno.clear();				
				for(auto &el : jrel["assets"])
				{
					const auto asset = engine::tool_asset(el, "denoland/deno");
					if(!asset) continue;
					std::string url = "https://github.com" + asset->path;
					if(url.contains("deno-x86_64-pc-windows-msvc.zip"))
					{
						url_latest_deno = url;
						deno_asset = *asset;
						size_latest_deno = asset->bytes;
						url_latest_deno_relnotes = jrel["html_url"];
						if(jrel.contains("tag_name") && jrel["tag_name"].is_string())
							ver_deno_latest = semver_t {jrel["tag_name"].get<std::string>()};
						break;
					}
				}
			}
		}
		if(thr_releases_deno.joinable())
			thr_releases_deno.detach();
	}};
}


void GUI::get_versions()
{
	thr_versions = std::thread {[this]
	{
		get_version_ffmpeg(false);
		if(X64 && !win7)
			get_version_deno();
		if(thr_ver_ffmpeg.joinable())
			thr_ver_ffmpeg.join();
		if(thr_ver_deno.joinable())
			thr_ver_deno.join();
		if(thr_versions.joinable())
			thr_versions.detach();
	}};
}


void GUI::get_version_deno()
{
	fs::path deno_path;
	if(!conf.ytdlp_path.empty())
		deno_path = conf.ytdlp_path.parent_path() / "deno.exe";
	if(deno_path.empty() || !fs::exists(deno_path))
		deno_path = appdir / "deno.exe";
	if(fs::exists(deno_path) && !thr_ver_deno.joinable())
	{
		thr_ver_deno = std::thread {[=, this]
		{
			auto ver {util::run_piped_process(L'\"' + deno_path.wstring() + L"\" --version")};
			if(ver.starts_with("deno "))
			{
				auto rawver {ver.substr(5, ver.find(' ', 5) - 5)};
				ver_deno = semver_t {rawver};
			}
		}};
	}
}


void GUI::get_version_ffmpeg(bool auto_detach)
{
	if(win7)
	{
		if(!conf.ffmpeg_path.empty())
		{
			struct stat result;
			if(stat((conf.ffmpeg_path / "ffmpeg.exe").string().data(), &result) == 0)
			{
				tm utc_tm {*gmtime(&result.st_mtime)};
				ver_ffmpeg.year = utc_tm.tm_year + 1900;
				ver_ffmpeg.month = utc_tm.tm_mon + 1;
				ver_ffmpeg.day = utc_tm.tm_mday;
			}
		}
	}
	else if(!thr_ver_ffmpeg.joinable())
	{
		thr_ver_ffmpeg = std::thread {[=, this]
		{
			if(!conf.ffmpeg_path.empty())
			{
				std::wstring cmd {L'\"' + (conf.ffmpeg_path / "ffmpeg.exe").wstring() + L"\" -version"};
				auto ver {util::run_piped_process(cmd)};
				auto pos {ver.find("--extra-version=")};
				if(pos != -1)
				{
					auto rawver {ver.substr(pos + 16, 8)};
					try
					{
						ver_ffmpeg.year = stoi(rawver.substr(0, 4));
						ver_ffmpeg.month = stoi(rawver.substr(4, 2));
						ver_ffmpeg.day = stoi(rawver.substr(6, 2));
					}
					catch(...)
					{
						outbox.append(L"", "[GUI] failed to get ffmpeg version! Falling back to file mtime.");
						struct stat result;
						if(stat((conf.ffmpeg_path / "ffmpeg.exe").string().data(), &result) == 0)
						{
							tm utc_tm {*gmtime(&result.st_mtime)};
							ver_ffmpeg.year = utc_tm.tm_year + 1900;
							ver_ffmpeg.month = utc_tm.tm_mon + 1;
							ver_ffmpeg.day = utc_tm.tm_mday;
						}
					}
				}
			}
			if(auto_detach && thr_ver_ffmpeg.joinable())
				thr_ver_ffmpeg.detach();
		}};
	}
}


bool GUI::is_ytlink(std::wstring url)
{
	auto pos {url.find(L"www.")};
	if(pos != -1)
		url.erase(pos, 4);
	pos = url.find(L"m.youtube.");
	if(pos != -1)
		url.erase(pos, 2);
	if(url.starts_with(L"https://music.youtube.com"))
		return true;
	if(url.starts_with(L"https://youtube.com/clip/"))
		return true;
	if(url.starts_with(L"https://youtube.com/") && url.size() > 20 || url.starts_with(L"youtube.com/") && url.size() > 12)
		return true;
	if(url.starts_with(L"https://youtu.be/") && url.size() > 17 || url.starts_with(L"youtu.be/") && url.size() > 9)
		return true;
	return false;
}


bool GUI::is_ytchan(std::wstring url)
{
	if(url.find(L"youtube.com/c/") != -1 || url.find(L"youtube.com/@") != -1 ||
		url.find(L"youtube.com/channel/") != -1 || url.find(L"youtube.com/user/") != -1)
		return true;
	auto pos {url.find(L"youtube.com/")};
	if(pos != -1 && url.size() > pos + 12 && url.find(L"watch?v=") == -1 && url.find(L"list=") == -1 && url.find(L"/live/") == -1
		&& url.find(L"music.youtube.com") == -1 && url.find(L"youtube.com/clip/") == -1 && url.find(L"youtube.com/shorts/") == -1)
		return true;
	return false;
}


bool GUI::is_scplaylist(std::wstring url)
{
	if(url.find(L"soundcloud.com/") != -1)
	{
		auto pos_in {url.find(L"?in=")}, pos_sets {url.find(L"/sets/")};
		if(pos_sets != -1 && pos_in == -1)
			return true;
	}
	return false;
}


void GUI::taskbar_overall_progress()
{
	ULONGLONG completed {0}, skip {0}, total {lbq.item_count()}, startable {0};
	if(i_taskbar && total > 1)
	{
		for(size_t cat {0}; cat < lbq.size_categ(); cat++)
		{
			for(auto &item : lbq.at(cat))
			{
				if(item.text(3) == "done")
					completed++;
				else if(item.text(3) == "skip")
					skip++;
				else startable++;
			}
		}
		total -= skip;
		if(completed || startable)
		{
			if(completed == total || !startable)
				i_taskbar->SetProgressState(hwnd, TBPF_NOPROGRESS);
			else 
			{
				if(completed == 0)
					i_taskbar->SetProgressValue(hwnd, 1, ULLONG_MAX);
				else i_taskbar->SetProgressValue(hwnd, completed, total);
			}
		}
		else i_taskbar->SetProgressState(hwnd, TBPF_NOPROGRESS);
	}
}


void GUI::request_downloads(bool selected_only, bool retry)
{
	if(inspector_open && !draft.empty())
	{
		::widgets::msgbox message {*this, l10n::tr("Pending changes")};
		message.icon(MB_ICONINFORMATION) << l10n::tr("Apply or cancel the pending changes before starting a download.");
		message();
		return;
	}
	if(g_exiting || loading_cached_items || removing_items || engine_install.valid() || updater_working || updater_working_deno)
		return;

	std::unordered_set<std::wstring> targets;
	std::vector<std::wstring> reinspect;
	for(size_t cat {0}; cat < lbq.size_categ(); ++cat)
		for(auto item : lbq.at(cat))
		{
			if((selected_only && !item.selected()) || item.checked())
				continue;
			const auto &url = item.value<lbqval_t>().url;
			if(!bottoms.contains(url))
				continue;
			auto &job {bottoms.at(url)};
			if(job.started || job.pending_start)
				continue;
			const auto status {item.text(3)};
			if(retry && status == "error" && !job.queue_info_ready)
			{
				if(!job.info_thread.joinable())
					reinspect.push_back(job.url);
				continue;
			}
			if(!job.queue_info_ready)
				continue;
			if(retry ? status == "error" : status == "queued" || status.starts_with("stopped"))
				targets.insert(url);
		}

	// Do not arm any transfer until the whole request has passed the disk
	// check. A modal warning can run the queue timer while awaiting a choice.
	if(!targets.empty() && !check_disk_space(targets)) return;
	if(g_exiting || removing_items || engine_install.valid() || updater_working || updater_working_deno) return;
	for(const auto &url : reinspect)
		add_url(url, true);
	for(const auto &url : targets)
		if(bottoms.contains(url) && !bottoms.at(url).started)
			bottoms.at(url).pending_start = true;
	pump_downloads();
}


void GUI::stop_downloads(bool selected_only)
{
	if(removing_items)
		return;
	for(size_t cat {0}; cat < lbq.size_categ(); ++cat)
		for(auto item : lbq.at(cat))
		{
			if(selected_only && !item.selected())
				continue;
			const auto &url = item.value<lbqval_t>().url;
			if(!bottoms.contains(url))
				continue;
			auto &job {bottoms.at(url)};
			job.pending_start = false;
			if(job.started && !job.finished)
			{
				job.working = false;
				item.text(3, "stopping");
			}
		}
	// Cancelling a run must not trigger the configured completion action.
	run_active = false;
	update_download_controls();
}


void GUI::update_download_controls()
{
	if(g_exiting || removing_items)
		return;
	bool selected_active {false}, selected_ready {false}, selected_failed {false};
	bool active {false}, ready {false};
	size_t running {}, waiting {}, index {};
	std::wstring name, progress;
	const auto parallel = l10n::tr("Parallel: ") + std::to_string(conf.max_concurrent_downloads);
	if(btn_parallel.caption() != parallel) btn_parallel.caption(parallel);
	const bool multiple {lbq.selected().size() > 1};
	for(size_t cat {0}; cat < lbq.size_categ(); ++cat)
		for(auto item : lbq.at(cat))
		{
			const auto &url {item.value<lbqval_t>().url};
			if(!bottoms.contains(url))
				continue;
			const auto &job {bottoms.at(url)};
			const auto status {item.text(3)};
			const bool busy {job.started || job.pending_start};
			const bool eligible {!busy && job.queue_info_ready && !item.checked() &&
				(status == "queued" || status.starts_with("stopped"))};
			++index;
			if(job.pending_start) ++waiting;
			if(job.started)
			{
				++running;
				if(name.empty() || url == qurl)
				{
					auto title = nana::to_wstring(item.text(2));
					if(title.size() > 28)
					{
						title.resize(IS_HIGH_SURROGATE(title[27]) ? 27 : 28);
						title += L"…";
					}
					name = L"#" + std::to_wstring(index) + L"  " + title;
					progress = status == "queued" || status == "started" ? l10n::tr(L"Starting...") : nana::to_wstring(l10n::status(status));
				}
			}
			active |= busy;
			ready |= eligible;
			if(item.selected())
			{
				selected_active |= busy;
				selected_ready |= eligible;
				selected_failed |= !busy && status == "error";
			}
		}
	show_activity(running, waiting, std::move(name), std::move(progress));
	const bool tracks_ready = !loading_cached_items && bottoms.contains(qurl) && !qurl.empty() &&
		bottoms.at(qurl).queue_info_ready && !bottoms.at(qurl).started;
	if(btn_tracks.enabled() != tracks_ready)
		btn_tracks.enabled(tracks_ready);
	const bool can_start {!loading_cached_items && !engine_install.valid() && !updater_working && !updater_working_deno};
	btn_disk_space.enable(!loading_cached_items && lbq.item_count());
	btn_start_queue.enable(ready && can_start);
	btn_stop_queue.enable(active);
	show_stop_button(active);
	btndl.enable(selected_active || (can_start && (selected_ready || selected_failed)));
	selection_action = selected_active ? download_action::stop :
		(selected_failed && !selected_ready ? download_action::retry : download_action::start);
	std::string action {l10n::tr("Start")};
	if(selection_action == download_action::stop)
		action = l10n::tr("Stop");
	else if(selection_action == download_action::retry)
		action = l10n::tr("Retry");
	if(l10n::polish)
		action += multiple ? " zaznaczone" : " pobieranie";
	else action += multiple ? " selected" : " download";
	if(btndl.caption() != action)
		btndl.caption(action);
}


void GUI::on_btn_dl()
{
	update_download_controls();
	if(!btndl.enabled())
		return;
	if(selection_action == download_action::stop)
		stop_downloads(true);
	else
		request_downloads(true, selection_action == download_action::retry);
}


// Only the UI thread schedules downloads. Each Start action marks the current
// eligible rows, so changing the selection or adding URLs cannot extend a run.
void GUI::pump_downloads()
{
	if(g_exiting || removing_items)
		return;

	unsigned occupied {0};
	bool active {false};
	for(auto &[url, ptr] : bottoms)
	{
		auto &job {*ptr};
		if(!job.started)
			continue;
		if(job.finished)
		{
			job.dl_thread.join();
			if(job.working || job.succeeded) ++processed;
			if(!job.received_outputs.empty()) job.outputs = std::move(job.received_outputs);
			if(job.timer_proc.started())
				job.timer_proc.stop();
			job.started = false;
			job.received_procmsg = false;
			auto item {lbq.item_from_value(url)};
			if(item != lbq.empty_item)
			{
				if(job.succeeded)
				{
					item.text(3, "done");
					job.keep_completed = job.retain_result;
					item.text(4, "---");
					item.text(8, job.received_size);
					if(!job.received_format.empty()) item.text(7, job.received_format);
				}
				else if(job.working)
					item.text(3, "error");
				else
				{
					item.text(3, "stopped");
					item.text(4, "---");
					outbox.append(url, "\n[GUI] Download stopped.\n");
				}
				if(item.text(3) != "done")
					queue_save_item(job, {item.text(1), item.text(2), item.text(3), item.text(4),
						item.text(5), item.text(6), item.text(7), item.text(8)}, true);
			}
			save_queue = true;
			taskbar_overall_progress();
			continue;
		}
		active = true;
		if(!job.released_slot)
			++occupied;
	}

	for(size_t cat {0}; cat < lbq.size_categ(); ++cat)
		for(auto item : lbq.at(cat))
		{
			const auto &url = item.value<lbqval_t>().url;
			if(!bottoms.contains(url))
				continue;
			auto &job {bottoms.at(url)};
			if(!job.pending_start)
				continue;
			if(item.checked() || !job.queue_info_ready || item.text(3) == "done")
			{
				job.pending_start = false;
				continue;
			}
			if(occupied >= std::max(1u, conf.max_concurrent_downloads) || engine_install.valid() || updater_working || updater_working_deno)
			{
				active = true;
				continue;
			}
			job.pending_start = false;
			use_ffmpeg_location = !ffmpeg_location_in_conf_file();
			start_download(job.url);
			run_active = active = true;
			++occupied;
		}

	update_download_controls();
	if(run_active && !active)
	{
		run_active = false;
		if(pwr_shutdown || pwr_hibernate || pwr_sleep)
			start_suspend_fm = true;
		else if(close_when_finished)
			close();
	}
}


bool GUI::lbq_has_scrollbar()
{
	nana::paint::graphics g {{100, 100}};
	g.typeface(lbq.typeface());
	const auto text_height {g.text_extent_size("mm").height};
	const auto item_height {text_height + lbq.scheme().item_height_ex};
	unsigned nitems {0};
	for(int cat {0}; cat < lbq.size_categ(); cat++)
		nitems += lbq.at(cat).size();
	nitems += lbq.size_categ() - 1;
	if(nitems * item_height > lbq.size().height - 25)
		return true;
	return false;
}


void GUI::adjust_lbq_headers()
{
	using namespace util;

	if(std::this_thread::get_id() == main_thread_id)
	{
		std::vector<size_t> cat_sizes {lbq.size_categ(), 0};
		for(int catidx {0}; catidx < lbq.size_categ(); catidx++)
			cat_sizes.push_back(lbq.at(catidx).size());
		auto it {std::max_element(cat_sizes.begin(), cat_sizes.end())};
		int largest_cat_size {0};
		if(it != cat_sizes.end())
			largest_cat_size = *it;

		nana::label l {*this};
		l.typeface(lbq.typeface());
		l.caption(std::to_string(largest_cat_size));
		const auto minw {l.measure(0).width};
		const auto padding {scale(14)};
		int col_zero_size {std::max(static_cast<int>(minw) + padding, scale(30))};

		auto zero {col_zero_size},
			one {scale(20 + !conf.col_site_text * 10) * conf.col_site_icon + scale(110) * conf.col_site_text},
			three {scale(116)},
			four {scale(80) * lbq.column_at(4).visible() + scale(16) * lbq_has_scrollbar()},
			five {scale(130) * lbq.column_at(5).visible()},
			six {scale(150) * lbq.column_at(6).visible()},
			seven {scale(60) * lbq.column_at(7).visible()},
			eight {scale(100) * lbq.column_at(8).visible()};

		lbq.column_at(0).width(zero);

		if(conf.col_site_icon || conf.col_site_text)
		{
			lbq.column_at(1).width(one);
			lbq.column_at(1).text(conf.col_site_text ? l10n::tr("Website") : "");
			if(!lbq.column_at(1).visible())
				lbq.column_at(1).visible(true);
		}
		else lbq.column_at(1).visible(false);

		const auto two_computed = std::max(scale(120), static_cast<int>(lbq.size().width) - (zero + one + three + four + five + six + seven + eight) - scale(9));
		lbq.column_at(2).width(two_computed);
	}
	else PostMessage(hwnd, WM_LBQ_HEADERS, 0, 0);
}


bool GUI::ffmpeg_location_in_conf_file()
{
	std::ifstream infile {conf.ytdlp_path.parent_path() / "yt-dlp.conf"};
	if(infile)
	{
		std::stringstream ss;
		ss << infile.rdbuf();
		if(ss.str().find("--ffmpeg-location") != -1)
			return true;
	}
	return false;
}


namespace
{
	// Read a bounded copy while OLE owns the data. A browser can offer both
	// the link target and a plain-text caption, so prefer the URL format.
	std::wstring drag_text(IDataObject &data)
	{
		const auto link = static_cast<CLIPFORMAT>(RegisterClipboardFormatW(L"UniformResourceLocatorW"));
		for(CLIPFORMAT format : {link, CLIPFORMAT(CF_UNICODETEXT), CLIPFORMAT(CF_TEXT)})
		{
			if(!format) continue;
			FORMATETC request {format, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
			STGMEDIUM medium {};
			if(FAILED(data.GetData(&request, &medium))) continue;
			struct release
			{
				STGMEDIUM &value;
				~release() { ReleaseStgMedium(&value); }
			} owner {medium};
			if(medium.tymed != TYMED_HGLOBAL || !medium.hGlobal) continue;
			const auto bytes = GlobalSize(medium.hGlobal);
			if(!bytes || bytes > 1024 * 1024) continue;
			auto raw = GlobalLock(medium.hGlobal);
			if(!raw) continue;
			struct unlock
			{
				HGLOBAL handle;
				~unlock() { GlobalUnlock(handle); }
			} lock {medium.hGlobal};
			std::wstring text;
			if(format == CF_TEXT)
			{
				auto chars = static_cast<const char *>(raw);
				auto count = static_cast<int>(std::find(chars, chars + bytes, '\0') - chars);
				text.resize(count);
				text.resize(MultiByteToWideChar(CP_ACP, 0, chars, count, text.data(), count));
			}
			else
			{
				auto chars = static_cast<const wchar_t *>(raw);
				text.assign(chars, std::find(chars, chars + bytes / sizeof(wchar_t), L'\0'));
			}
			if(!intake::parse(text, [](const auto &) { return false; }).urls.empty()) return text;
		}
		return {};
	}
}

HRESULT STDMETHODCALLTYPE GUI::QueryInterface(REFIID iid, void **result)
{
	if(!result) return E_POINTER;
	*result = nullptr;
	if(iid != IID_IUnknown && iid != IID_IDropTarget) return E_NOINTERFACE;
	*result = static_cast<IDropTarget *>(this);
	AddRef();
	return S_OK;
}

HRESULT STDMETHODCALLTYPE GUI::DragEnter(IDataObject *data, DWORD keys, POINTL position, DWORD *effect)
{
	drag_links.clear();
	if(!data || !effect) return E_INVALIDARG;
	try { drag_links = drag_text(*data); }
	catch(...) { *effect = DROPEFFECT_NONE; return E_FAIL; }
	return DragOver(keys, position, effect);
}

HRESULT STDMETHODCALLTYPE GUI::DragOver(DWORD, POINTL, DWORD *effect)
{
	if(!effect) return E_POINTER;
	const auto allowed = *effect;
	*effect = DROPEFFECT_NONE;
	if(!drag_links.empty() && !g_exiting && IsWindowEnabled(hwnd))
		*effect = allowed & DROPEFFECT_COPY ? DROPEFFECT_COPY : allowed & DROPEFFECT_LINK;
	return S_OK;
}

HRESULT STDMETHODCALLTYPE GUI::DragLeave()
{
	drag_links.clear();
	return S_OK;
}

HRESULT STDMETHODCALLTYPE GUI::Drop(IDataObject *, DWORD keys, POINTL position, DWORD *effect)
{
	if(!effect) return E_POINTER;
	DragOver(keys, position, effect);
	std::wstring links;
	links.swap(drag_links);
	if(*effect == DROPEFFECT_NONE) return S_OK;
	// Never enter a modal message loop inside Drop. The browser's DoDragDrop
	// cannot finish until this method returns. The queue timer opens Add links.
	try
	{
		if(!pending_review_links.empty()) pending_review_links += L'\n';
		pending_review_links += links;
	}
	catch(...) { *effect = DROPEFFECT_NONE; return E_OUTOFMEMORY; }
	return S_OK;
}
