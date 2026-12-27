#include "gui.hpp"
#include "control_marks.hpp"
#include <nana/gui/filebox.hpp>
#include <cmath>

namespace
{
	using util::scale;

	struct geometry
	{
		int header = scale(38), row = scale(60);
		int end, size, format, folder, output;
		bool compact;
		explicit geometry(int width, bool show_format = false)
		{
			compact = width < scale(720);
			end = width - scale(12);
			size = end - scale(102);
			format = size - (show_format ? scale(compact ? 82 : 114) : 0);
			folder = format - (compact ? scale(show_format ? 107 : 132) :
				std::clamp(width / (show_format ? 5 : 4), scale(155), scale(330)));
			output = folder - scale(width < scale(610) ? 120 : 146);
		}
	};

	std::string estimate_label(const queue_view::estimate &size)
	{
		std::string result;
		if(size.bytes || !size.unknown) result = "~" + util::int_to_filesize(size.bytes, false);
		if(size.unknown)
			result += (result.empty() ? "" : " + ") + std::to_string(size.unknown) + l10n::tr(" unknown");
		return result;
	}

	std::wstring shorten(nana::paint::graphics &g, const std::wstring &text, int width, bool tail)
	{
		if(width <= 0) return {};
		if(g.text_extent_size(text).width <= width) return text;
		auto clip = [&](size_t n) -> std::wstring
		{
			size_t cut = tail ? text.size() - n : n;
			if(cut && cut < text.size() && IS_LOW_SURROGATE(text[cut])) cut += tail ? 1 : -1;
			return tail ? L"…" + text.substr(cut) : text.substr(0, cut) + L"…";
		};
		size_t lo = 0, hi = text.size();
		while(hi > lo + 1)
		{
			auto mid = (lo + hi) / 2;
			if(g.text_extent_size(clip(mid)).width <= width) lo = mid;
			else hi = mid;
		}
		return clip(lo);
	}
}

void GUI::make_queue_view()
{
	using namespace nana;
	plc_queue["table"] << table;
	plc_queue["editor"] << inspector;
	plc_queue["queue_title"] << queue_title;
	plc_queue["queue_status"] << queue_status;
	plc_queue["activity"] << activity;
	plc_queue.field_display("activity", false);
	plc_queue["parallel"] << btn_parallel;
	conf.max_concurrent_downloads = std::clamp(conf.max_concurrent_downloads, 1u, 10u);
	btn_parallel.tooltip(l10n::tr("Maximum simultaneous downloads. A lower limit applies as current transfers finish."));
	btn_parallel.events().click([this]
	{
		::widgets::Menu menu;
		menu.item_pixels(27);
		unsigned choice {};
		for(unsigned i = 1; i <= 10; ++i)
			menu.append(std::to_string(i) + (i == 1 ? l10n::tr(" download") : l10n::tr(" downloads")),
				[&, i](menu::item_proxy) { choice = i; }).checked(i == conf.max_concurrent_downloads);
		menu.popup_await(btn_parallel, 0, btn_parallel.size().height);
		if(!choice || choice == conf.max_concurrent_downloads) return;
		conf.max_concurrent_downloads = choice;
		save_queue = true;
		pump_downloads();
	});
	const auto module = GetModuleHandleW(nullptr);
	if(auto resource = FindResourceW(module, MAKEINTRESOURCEW(219), RT_RCDATA))
		if(auto data = LoadResource(module, resource))
			activity_gear.open(LockResource(data), SizeofResource(module, resource));
	activity_timer.interval(std::chrono::milliseconds {50});
	activity_timer.elapse([this] { if(!g_exiting) API::refresh_window(activity); });
	drawing {activity}.draw([this](paint::graphics &g)
	{
		using ::widgets::theme;
		g.rectangle(true, theme::fmbg);
		if(activity_title.empty()) return;
		const int side = scale(28), x = side + scale(10), cy = int(g.height())/2;
		const int frame = activity_timer.started() ? int(GetTickCount64()/50 % 72) : 0;
		if(!activity_gear.empty())
			activity_gear.stretch({frame % 9 * 96, frame / 9 * 96, 96, 96}, g,
				{0, cy - side/2, unsigned(side), unsigned(side)});
		const int space = std::max(0, int(g.width()) - x);
		g.typeface(paint::font_info {::widgets::queue_font, 10, {600}});
		g.string({x, cy-scale(20)}, shorten(g, activity_title, space, false), theme::Label_fg);
		g.typeface(paint::font_info {::widgets::queue_font, 9, {500}});
		const int remaining = space - int(g.text_extent_size(activity_percent).width) - scale(5);
		g.string({x, cy+scale(1)}, shorten(g, activity_item, remaining, false) + activity_percent,
			theme::is_dark() ? color {"#65efa6"} : color {"#126343"});
	});
	plc_queue["btn_view"] << btn_view;
	plc_queue.field_display("editor", false);
	plc_queue.field_display("url_line", false);
	slide_editor.interval(std::chrono::milliseconds {16});
	slide_editor.elapse([this]
	{
		if(g_exiting || !inspector_open || ++slide_step >= 8)
		{
			slide_editor.stop();
			if(!g_exiting) plc_queue.collocate();
			return;
		}
		const auto w = static_cast<int>(inspector.size().width);
		auto remaining = 8 - slide_step;
		inspector.move(static_cast<int>(queue_panel.size().width) - w + w * remaining * remaining / 64, inspector.pos().y);
	});
	table_scroll.create(table);
	table_scroll.hide();
	API::tabstop(table, true);
	drawing {table}.draw([this](paint::graphics &g) { draw_table(g); });
	table.events().resized([this] { arrange_table(); });
	auto wheel = [this](const arg_wheel &a)
	{
		scroll_to(a.upwards ? scroll.offset - std::min<size_t>(2, scroll.offset) : scroll.offset + 2);
	};
	table.events().mouse_wheel(wheel);
	table_scroll.events().mouse_wheel(wheel);
	drawing {table_scroll}.draw([this](paint::graphics &g)
	{
		using ::widgets::theme;
		g.rectangle(true, theme::lbbg);
		if(!scroll.last) return;
		const auto accent = theme::is_dark() ? color {"#65efa6"} : color {"#126343"};
		const auto tint = scroll.grip >= 0 ? accent : theme::lbbg.blend(accent, scroll.hover ? .78 : .49);
		const int w = scale(scroll.hover || scroll.grip >= 0 ? 9 : 7);
		const int x = (int(g.width()) - w)/2;
		g.rectangle({int(g.width()/2)-1, 0, 2, g.height()}, true, theme::lbbg.blend(theme::lbfg, .13));
		g.round_rectangle({x, scroll.top(), unsigned(w), unsigned(scroll.thumb)}, w, w, tint, true, tint);
	});
	table_scroll.events().mouse_down([this](const arg_mouse &a)
	{
		if(!a.is_left_button()) return;
		const int y = a.pos.y - scroll.top();
		if(y < 0) scroll_to(scroll.offset - std::min(scroll.page, scroll.offset));
		else if(y >= scroll.thumb) scroll_to(scroll.offset + scroll.page);
		else
		{
			scroll.grip = y;
			table_scroll.set_capture(true);
			API::refresh_window(table_scroll);
		}
	});
	table_scroll.events().mouse_move([this](const arg_mouse &a)
	{
		if(scroll.grip >= 0 && a.is_left_button()) scroll_to(scroll.at(a.pos.y - scroll.grip));
		if(!scroll.hover) { scroll.hover = true; API::refresh_window(table_scroll); }
	});
	table_scroll.events().mouse_up([this]
	{
		if(scroll.grip < 0) return;
		scroll.grip = -1;
		table_scroll.release_capture();
		API::refresh_window(table_scroll);
	});
	table_scroll.events().mouse_leave([this] { scroll.hover = false; API::refresh_window(table_scroll); });
	table.events().mouse_up([this](const arg_mouse &a) { table_click(a); });
	table.events().focus([this] { API::refresh_window(table); });
	table.events().mouse_move([this](const arg_mouse &arg)
	{
		const geometry geo(table.size().width);
		int line = arg.pos.y < geo.header ? -1 : (arg.pos.y - geo.header) / geo.row;
		if(hover_line != line)
		{
			hover_line = line;
			API::refresh_window(table);
		}
	});
	table.events().mouse_leave([this] { hover_line = -1; API::refresh_window(table); });
	btn_view.events().click([this] { show_view_menu(); });
	btn_view.tooltip(l10n::tr("Group by folder, change columns or show advanced settings."));
	btn_start_queue.primary(true);
	btn_add_links.caption(l10n::tr("+  Add links"));
	btn_stop_queue.caption(l10n::tr("Stop queue"));

	inspector_layout.div(R"(vert margin=[15,16,12,16]
		<title weight=28> <count weight=23> <weight=12>
		<l_mode weight=22> <mode weight=32> <weight=9>
		<l_height weight=22> <height_choice weight=32> <weight=9>
		<l_container weight=22> <container_choice weight=32> <weight=9>
		<l_folder weight=22> <path weight=26>
		<weight=31 <browse> <weight=8> <reset>> <weight=14>
		<size weight=24> <weight=10>
		<apply weight=35> <weight=8> <cancel weight=31> <>)");
	inspector_layout["title"] << edit_title;
	inspector_layout["count"] << edit_count;
	inspector_layout["l_mode"] << edit_output;
	inspector_layout["mode"] << batch_mode;
	inspector_layout["l_height"] << edit_height;
	inspector_layout["height_choice"] << batch_height;
	inspector_layout["l_container"] << edit_container;
	inspector_layout["container_choice"] << batch_container;
	inspector_layout["l_folder"] << edit_folder;
	inspector_layout["path"] << edit_path;
	inspector_layout["browse"] << batch_browse;
	inspector_layout["reset"] << batch_default;
	inspector_layout["size"] << edit_size;
	inspector_layout["apply"] << batch_apply;
	inspector_layout["cancel"] << batch_cancel;
	inspector_layout.collocate();

	batch_mode.push_back(l10n::tr("Keep current outputs"));
	for(auto text : mode_names) batch_mode.push_back(text);
	batch_height.push_back(l10n::tr("Keep current limits"));
	for(auto h : heights) batch_height.push_back(height_name(h));
	batch_container.push_back(l10n::tr("Keep current containers"));
	for(auto text : containers) batch_container.push_back(text);
	batch_container.tooltip(l10n::tr("Applies to video presets. Automatic can produce MP4 or WebM. Advanced stream selections stay unchanged."));
	batch_container.events().selected([this]
	{
		if(loading_editor) return;
		const auto id = batch_container.option();
		if(id > std::size(containers)) return;
		draft.container.reset();
		if(id) draft.container = static_cast<unsigned>(id - 1);
		refresh_inspector();
	});
	batch_mode.events().selected([this]
	{
		if(loading_editor) return;
		auto id = batch_mode.option();
		if(id > std::size(mode_names)) return;
		draft.mode.reset();
		if(id) draft.mode = static_cast<unsigned>(id - 1);
		if(id && !includes_video(static_cast<output_mode>(id - 1)))
		{
			draft.height.reset();
			draft.container.reset();
			loading_editor = true;
			batch_height.option(0);
			batch_container.option(0);
			loading_editor = false;
		}
		refresh_inspector();
	});
	batch_height.events().selected([this]
	{
		if(loading_editor) return;
		auto id = batch_height.option();
		if(id > heights.size()) return;
		draft.height.reset();
		if(id) draft.height = heights[id - 1];
		refresh_inspector();
	});
	batch_browse.events().click([this]
	{
		const auto targets = editing;
		folderbox box {*this, draft.folder ? fs::path(*draft.folder) : conf.outpath};
		box.allow_multi_select(false);
		box.title(l10n::tr("Select destination for the selected items"));
		auto paths = box();
		if(!paths.empty() && targets == editing)
		{
			draft.folder = util::to_relative_path(paths.front()).wstring();
			refresh_inspector();
		}
	});
	batch_default.events().click([this] {
		draft.folder = util::get_sys_folder(FOLDERID_Downloads);
		refresh_inspector();
	});
	batch_cancel.events().click([this] { select_view({}); });
	batch_apply.events().click([this] {
		auto keys = editing;
		auto changes = draft;
		commit_edits(keys, changes);
	});
	batch_apply.primary(true);
	batch_default.tooltip(l10n::tr("Use the current Windows user's Downloads folder."));
	batch_cancel.tooltip(l10n::tr("Discard these edits and clear the selection."));
	batch_height.tooltip(l10n::tr("Limits the height of video jobs. Other output modes are unaffected."));
	style_queue();
}

void GUI::style_queue()
{
	using widgets::theme;
	if(!table_scroll.handle()) return;
	const auto dpi = nana::API::screen_dpi(true);
	// Static EwP gear at 100, 125, 150, 175, 200, 250 and 300 percent.
	const int gear_id = (theme::is_dark() ? 0 : 10) + (dpi < 108 ? 220 : dpi < 132 ? 221 : dpi < 156 ? 222 :
		dpi < 180 ? 223 : dpi < 216 ? 224 : dpi < 264 ? 225 : 226);
	const auto module = GetModuleHandleW(nullptr);
	if(auto gear = FindResourceW(module, MAKEINTRESOURCEW(gear_id), RT_RCDATA))
		if(auto data = LoadResource(module, gear))
			btn_settings.image(LockResource(data), SizeofResource(module, gear));

	queue_panel.bgcolor(theme::fmbg);
	table.bgcolor(theme::lbbg);
	table_scroll.bgcolor(theme::lbbg);
	nana::API::refresh_window(table_scroll);
	inspector.bgcolor(theme::lb_headerbg);
	for(auto label : {&queue_title, &queue_status, &l_queue_size, &edit_title, &edit_count, &edit_output,
		&edit_height, &edit_container, &edit_folder, &edit_path, &edit_size})
	{
		label->text_align(nana::align::left, nana::align_v::center);
		label->typeface(nana::paint::font_info {widgets::queue_font, 10, {500}});
		label->fgcolor(theme::Label_fg);
	}
	queue_title.typeface(nana::paint::font_info {widgets::queue_font, 18, {700}});
	edit_title.typeface(nana::paint::font_info {widgets::queue_font, 12, {700}});
	for(auto btn : {&btn_view, &btn_settings, &btn_qact, &btn_add_links, &btn_start_queue,
		&btn_stop_queue, &btn_parallel, &btn_disk_space, &batch_browse, &batch_default, &batch_apply, &batch_cancel})
		btn->refresh_theme();
	for(auto box : {&batch_mode, &batch_height, &batch_container})
		box->typeface(nana::paint::font_info {widgets::queue_font, 10});
	nana::API::refresh_window(table);
}

void GUI::show_activity(size_t running, size_t waiting, std::wstring name, std::wstring progress)
{
	const bool busy = running || waiting;
	const bool was_busy = !activity_title.empty();
	if(busy)
	{
		activity_title = l10n::tr(L"In progress ") + std::to_wstring(processed) + L"/" +
			std::to_wstring(processed + running + waiting) + L"   ·   " + std::to_wstring(running) + l10n::tr(L" active");
		activity_item = running ? std::move(name) : l10n::tr(L"Waiting for a slot");
		activity_percent = progress.empty() ? L"" : L"   " + progress;
	}
	else
	{
		processed = 0;
		activity_title.clear();
	}
	if(busy != was_busy)
	{
		plc_queue.field_display("queue_status", !busy);
		plc_queue.field_display("activity", busy);
		plc_queue.collocate();
		BOOL animate = TRUE;
		SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animate, 0);
		if(busy && animate) activity_timer.start();
		else activity_timer.stop();
	}
	if(busy) nana::API::refresh_window(activity);
}

void GUI::show_stop_button(bool active)
{
	if(stopping_button == active) return;
	stopping_button = active;
	plc_queue.field_display("btn_start_queue", !active);
	plc_queue.field_display("btn_stop_queue", active);
	plc_queue.collocate();
}

void GUI::show_view_menu()
{
	using namespace nana;
	int choice {};
	::widgets::Menu menu;
	menu.item_pixels(28);
	menu.append(l10n::tr("Group by folder"), [&](menu::item_proxy) { choice = 1; }).checked(conf.group_by_folder);
	menu.append(l10n::tr("Show advanced settings"), [&](menu::item_proxy) { choice = 2; }).checked(advanced);
	menu.append(l10n::tr("Detailed columns and reordering"), [&](menu::item_proxy) { choice = 3; }).checked(detailed);
	menu.append_splitter();
	menu.append(l10n::tr("Show output"), [&](menu::item_proxy) { choice = 4; }).enabled(!qurl.empty());
	menu.popup_await(btn_view, 0, btn_view.size().height);
	if(!choice) return;
	if(choice == 4) return show_output();
	if((choice == 2 || choice == 3) && editing.empty() && !qurl.empty() && !detailed)
		select_view({qurl});
	if(choice == 1)
	{
		conf.group_by_folder = !conf.group_by_folder;
		detailed = false;
		folded.clear();
		scroll_to(0);
	}
	if(choice == 2)
	{
		advanced = !advanced;
		if(advanced && expcol.collapsed()) expcol.events().click.emit({}, expcol);
		get_place().field_display("Bottom", advanced);
		collocate();
	}
	if(choice == 3)
	{
		detailed = !detailed;
		if(detailed) conf.group_by_folder = false;
	}
	plc_queue.field_display("url_line", advanced);
	plc_queue.field_display("table", !detailed);
	plc_queue.field_display("lbq", detailed);
	rebuild_view(true);
	plc_queue.collocate();
	if(detailed) { adjust_lbq_headers(); lbq.focus(); }
	else table.focus();
}

void GUI::rebuild_view(bool force)
{
	if(g_exiting || erasing_rows || removing_items || loading_cached_items || !table.handle()) return;
	std::vector<queue_view::row> rows;
	std::set<std::wstring> keys;
	size_t ready = 0, finished = 0, inspecting = 0;
	for(size_t cat = 0; cat < lbq.size_categ(); ++cat)
		for(auto item : lbq.at(cat))
		{
			const auto &url = item.value<lbqval_t>().url;
			if(!bottoms.contains(url)) continue;
			auto &job = bottoms.at(url);
			std::string format;
			switch(job.mode)
			{
			case output_mode::video:
				format = job.max_height == best_available ? l10n::tr("Best") : job.max_height ? height_name(job.max_height) : l10n::tr("Video");
				break;
			case output_mode::original_audio: format = l10n::tr("Original"); break;
			case output_mode::wav: format = "WAV"; break;
			case output_mode::mp3: format = "MP3"; break;
			case output_mode::subtitles: format = l10n::tr("Subtitles"); break;
			case output_mode::video_original: format = l10n::tr("Video + audio"); break;
			case output_mode::video_wav: format = l10n::tr("Video + WAV"); break;
			case output_mode::video_mp3: format = l10n::tr("Video + MP3"); break;
			}
			if(job.using_custom_fmt() || job.use_strfmt) format = l10n::tr("Custom");
			auto title = item.text(2), state = item.text(3);
			const bool included = !item.checked() && state != "skip" && state != "done";
			if(state == "done") ++finished;
			if(!job.queue_info_ready && state != "error" && state != "done" && state != "skip" && state != "stopped")
			{
				state = l10n::tr("Inspecting...");
				++inspecting;
				if(title.empty() || title == "...")
				{
					auto host = url.find(L"://");
					if(host != std::wstring::npos)
					{
						host += 3;
						auto domain = url.substr(host, url.find_first_of(L"/?#", host) - host);
						if(domain.find(L'@') == std::wstring::npos) title = nana::to_utf8(domain);
					}
				}
			}
			else if(state == "queued" && included && !job.started && !job.pending_start)
			{
				state = l10n::tr("Ready");
				++ready;
			}
			if(job.queue_info_ready && job.vidinfo.is_object())
			{
				auto duration = job.vidinfo.find("duration");
				if(duration != job.vidinfo.end() && duration->is_number())
				{
					double seconds = duration->get<double>();
					if(seconds > 0 && seconds < 8640000)
					{
						int t = static_cast<int>(seconds);
						auto two = [](int v) { return std::to_string(v + 100).substr(1); };
						state += "   ·   " + (t >= 3600 ? std::to_string(t/3600) + ":" : "") + two(t/60%60) + ":" + two(t%60);
					}
				}
			}
			if(title.empty() || title == "...") title = l10n::tr("Item ") + item.text(0);
			if(item.selected()) keys.insert(url);
			const auto folder = job.outpath.lexically_normal().wstring();
			auto bytes = included ? job.storage_estimate().output : std::optional<std::uint64_t>{};
			auto size = item.text(8);
			if(size == "---" || size == "...") size = l10n::tr("Unknown");
			auto details = item.text(7);
			if(!job.keep_completed)
			{
				if(job.use_strfmt) details = item.text(5);
				else if(includes_video(job.mode) && !job.using_custom_fmt())
				{
					details = job.container ? containers[job.container] : "Auto";
					if(has_companion(job.mode)) details += job.mode == output_mode::video_wav ?
						" + WAV" : job.mode == output_mode::video_mp3 ? " + MP3" : " + audio";
				}
				else if(!job.queue_info_ready && (details.empty() || details == "---")) details = "...";
			}
			rows.push_back({url, folder, title, state, format, size, bytes, item.selected(), included,
				queue_options_editable(item) && !job.pending_start, details});
		}
	if(!force && rows == view_rows) return;
	view_rows = std::move(rows);
	view_lines = queue_view::project(view_rows, conf.group_by_folder, folded);
	queue_title.caption(l10n::tr("Queue: ") + std::to_string(view_rows.size()));
	auto count = [](size_t n, const char *suffix, const char *label)
	{
		return l10n::polish ? label + std::to_string(n) : std::to_string(n) + suffix;
	};
	std::string status = count(ready, " ready", "Gotowe: ");
	if(inspecting) status = l10n::tr("Inspecting ") + std::to_string(inspecting) + "     /     " + status;
	if(finished) status += "     /     " + count(finished, " completed", "Pobrano: ");
	if(view_rows.empty()) status = l10n::tr("Add links or paste with Ctrl+V");
	if(!keys.empty()) status += "     /     " + count(keys.size(), " selected", "Zaznaczono: ");
	if(conf.common_dl_options) status += l10n::tr("     /     Shared options");
	queue_status.caption(status);
	const bool show = keys.size() > 1 && !detailed && !advanced;
	if(keys != editing || show != inspector_open)
	{
		editing = keys;
		draft = {};
		loading_editor = true;
		batch_mode.option(0);
		batch_height.option(0);
		batch_container.option(0);
		loading_editor = false;
	}
	if(show != inspector_open)
	{
		inspector_open = show;
		slide_editor.stop();
		plc_queue.field_display("editor", show);
		plc_queue.collocate();
		BOOL animate {};
		if(show && SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animate, 0) && animate)
		{
			slide_step = 0;
			inspector.move(static_cast<int>(queue_panel.size().width), inspector.pos().y);
			slide_editor.start();
		}
	}
	if(show) refresh_inspector();
	arrange_table();
}

void GUI::refresh_inspector()
{
	queue_view::estimate subtotal;
	std::wstring path;
	unsigned editable {};
	for(const auto &row : view_rows)
		if(row.selected)
		{
			auto preview = row;
			if(row.editable)
			{
				++editable;
				if(row.included && !draft.empty() && bottoms.contains(row.key))
					preview.bytes = bottoms.at(row.key).storage_estimate(draft).output;
			}
			subtotal.add(preview);
			if(path.empty()) path = row.folder;
			else if(path != row.folder) path = l10n::tr(L"Keep current folders");
		}
	const bool writable = !conf.common_dl_options && editable > 0;
	edit_count.caption(conf.common_dl_options ? l10n::tr("Shared options enabled") :
		std::to_string(editing.size()) + l10n::tr(" selected   /   ") + std::to_string(editable) + l10n::tr(" editable"));
	edit_size.caption(l10n::tr("Selected: ") + estimate_label(subtotal));
	if(draft.folder) path = *draft.folder;
	edit_path.tooltip(nana::to_utf8(path));
	edit_path.caption(path);
	while(path.size() > 4 && edit_path.measure(2000).width > edit_path.size().width)
	{
		path.erase(0, IS_HIGH_SURROGATE(path.front()) ? 2 : 1);
		edit_path.caption(L"…" + path);
	}
	batch_apply.enable(writable && !draft.empty());
	batch_mode.enabled(writable);
	batch_height.enabled(writable && (!draft.mode || includes_video(static_cast<output_mode>(*draft.mode))));
	batch_container.enabled(writable && (!draft.mode || includes_video(static_cast<output_mode>(*draft.mode))));
	batch_browse.enable(writable);
	batch_default.enable(writable);
}

void GUI::arrange_table()
{
	if(!table_scroll.handle() || !table.size().width) return;
	const geometry geo(table.size().width);
	const int height = std::max(1, static_cast<int>(table.size().height) - geo.header);
	const size_t page = std::max(1, height / geo.row);
	const auto amount = view_lines.size();
	const auto width = static_cast<unsigned>(scale(15));
	table_scroll.move(nana::rectangle {static_cast<int>(table.size().width - width), geo.header, width, static_cast<unsigned>(height)});
	scroll.layout(amount, page, height, scale(28));
	if(!scroll.last)
	{
		if(scroll.grip >= 0) table_scroll.release_capture();
		scroll.grip = -1;
		table_scroll.hide();
	}
	else table_scroll.show();
	nana::API::refresh_window(table_scroll);
	nana::API::refresh_window(table);
}

void GUI::scroll_to(size_t first)
{
	first = std::min(first, scroll.last);
	if(first == scroll.offset) return;
	scroll.offset = first;
	nana::API::refresh_window(table_scroll);
	nana::API::refresh_window(table);
}


void GUI::draw_table(nana::paint::graphics &g)
{
	using namespace nana;
	using ::widgets::theme;
	const int width = g.size().width, height = g.size().height;
	const geometry geo(width - (table_scroll.visible() ? scale(15) : 0), conf.col_format);
	if(!width || !height) return;
	const auto bg = theme::lbbg, fg = theme::lbfg;
	const auto muted = fg.blend(bg, theme::is_dark() ? .25 : .16);
	const auto rule = bg.blend(fg, theme::is_dark() ? .13 : .24);
	const auto accent = theme::is_dark() ? color {"#65efa6"} : color {"#126343"};
	const auto picked = theme::is_dark() ? bg.blend(accent, .12) : theme::lbselbg;
	const auto bar = theme::lb_headerbg;
	const bool classic = !theme::is_dark() && !conf.cb_custom_light_theme;
	const auto header = classic ? color {"#132e30"} : bar;
	const auto heading = classic ? color {"#f1fff0"} : muted;
	const int pad = scale(14), title_x = scale(46);
	auto rect = [&](int x, int y, int w, int h, color c, bool solid = true)
	{
		if(w > 0 && h > 0) g.rectangle({x,y,static_cast<unsigned>(w),static_cast<unsigned>(h)},solid,c);
	};
	auto text = [&](int x, int y, int w, std::wstring value, color c, bool tail = false, bool right = false, bool center = false)
	{
		auto t = shorten(g, value, w, tail);
		auto ext = g.text_extent_size(t);
		const int space = w - static_cast<int>(ext.width);
		g.string({x + (center ? space/2 : right ? space : 0), y - static_cast<int>(ext.height / 2)}, t, c);
	};
	auto tick = [&](int cy, bool checked, bool partial, color surface, color ink)
	{
		const int side = scale(16), y = cy - side / 2;
		if(partial)
		{
			rect(pad, y, side, side, classic && cy == geo.header/2 ? color {"#65efa6"} : accent);
			rect(pad+scale(3), cy-1, side-scale(6), scale(2), surface);
		}
		else control_marks::choice(g, {pad, y, unsigned(side), unsigned(side)}, surface, ink, checked, false, true, false);
	};
	auto chevron = [&](int x, int y, bool closed)
	{
		const int side = scale(16);
		control_marks::chevron(g, {x-side/2, y-side/2, unsigned(side), unsigned(side)}, bar, muted, false, closed);
	};
	const paint::font small {::widgets::queue_font, 9, {500}};
	const paint::font normal {::widgets::queue_font, 10, {500}};
	const paint::font strong {::widgets::queue_font, 10.5, {600}};
	g.rectangle(true, bg);
	rect(0,0,width,geo.header,header);
	if(classic) rect(0,geo.header-scale(2),width,scale(2),color {"#11a762"});
	g.typeface(paint::font_info {::widgets::queue_font, 9.5, {600}});
	tick(geo.header/2, !view_rows.empty() && editing.size() == view_rows.size(), !editing.empty() && editing.size() != view_rows.size(),header,heading);
	text(title_x,geo.header/2,geo.output-title_x,l10n::tr(L"Title"),heading);
	text(geo.output,geo.header/2,geo.folder-geo.output,l10n::tr(L"Output"),heading);
	const auto destination = l10n::tr(L"Destination");
	const int folder_width = geo.format - geo.folder;
	text(geo.folder,geo.header/2,folder_width,
		int(g.text_extent_size(destination).width) + scale(6) > folder_width ? L"Folder" : destination,heading);
	if(conf.col_format) text(geo.format,geo.header/2,geo.size-geo.format,L"Format",heading,false,false,true);
	text(geo.size,geo.header/2,geo.end-geo.size,l10n::tr(L"Size"),heading,false,true);
	if(view_rows.empty())
	{
		const int x = width/2, y = (height+geo.header)/2;
		g.typeface(paint::font_info {::widgets::queue_font, 14, {600}});
		std::wstring label = l10n::tr(L"Your queue is empty");
		g.string({x-static_cast<int>(g.text_extent_size(label).width/2),y-scale(26)},label,fg);
		g.typeface(normal);
		label = l10n::tr(L"Add a video, a playlist or a TXT list to get started.");
		g.string({x-static_cast<int>(g.text_extent_size(label).width/2),y+scale(7)},label,muted);
	}
	const size_t offset = scroll.offset;
	for(size_t i = offset; i < view_lines.size(); ++i)
	{
		int y = geo.header + static_cast<int>(i - offset)*geo.row, cy = y + geo.row/2;
		if(y+geo.row > height) break;
		auto &line = view_lines[i];
		const auto &r = view_rows[line.index];
		if(line.heading)
		{
			rect(0,y,width,geo.row,bar);
			tick(cy,line.selected == line.count,line.selected && line.selected != line.count,bar,muted);
			chevron(title_x,cy,folded.contains(r.folder));
			g.typeface(small);
			const auto subtotal = to_wstring(estimate_label(line.subtotal));
			const int w = (std::min)(int(g.text_extent_size(subtotal).width) + pad, geo.end / 2);
			text(geo.end-w,cy,w,subtotal,muted,false,true);
			g.typeface(strong);
			text(title_x+pad,cy,geo.end-title_x-w-pad,r.folder+L"   ("+std::to_wstring(line.count)+L")",accent,true);
			continue;
		}
		const bool hover = static_cast<int>(i - offset) == hover_line;
		const auto surface = r.selected ? picked : hover ? theme::lbhilite :
			classic && (line.index & 1) ? bg.blend(fg, .045) : bg;
		rect(0,y,width,geo.row,surface);
		if(r.selected) rect(0,y,scale(3),geo.row,accent);
		rect(0,y+geo.row-1,width,1,rule);
		tick(cy,r.selected,false,surface,muted);
		const int title_w = geo.output-title_x-pad;
		g.typeface(strong);
		text(title_x,cy-scale(10),title_w,to_wstring(r.title),fg);
		g.typeface(small);
		const auto state = r.status.starts_with("error") ? theme::Text_fg_error : r.status.starts_with("done") ? accent : muted;
		text(title_x,cy+scale(11),title_w,L"#"+std::to_wstring(line.index+1)+L"   ·   "+to_wstring(l10n::status(r.status)),state);
		g.typeface(normal);
		const auto field = r.editable && !conf.common_dl_options ? accent : muted;
		const auto icon = geo.output;
		const bool audio = r.output == l10n::tr("Original") || r.output == "WAV" || r.output == "MP3";
		const auto tone = audio || !theme::is_dark() ? field : color {"#adbeff"};
		if(audio)
		{
			int k = 0;
			for(int h : {5, 11, 16, 8, 12})
			{
				rect(icon+scale(k*3),cy-scale(h)/2,scale(2),scale(h),tone);
				++k;
			}
		}
		else
		{
			rect(icon,cy-scale(6),scale(15),scale(12),tone,false);
			if(r.output == l10n::tr("Subtitles"))
			{
				rect(icon+scale(3),cy,scale(9),1,tone);
				rect(icon+scale(3),cy+scale(3),scale(7),1,tone);
			}
			else
				for(int j = 0; j < scale(5); ++j)
					rect(icon+scale(6)+j,cy-(scale(5)-j)/2,1,scale(5)-j,tone);
		}
		text(geo.output+scale(21),cy,geo.folder-geo.output-scale(50),to_wstring(r.output),fg);
		if(r.editable && !conf.common_dl_options)
		{
			const int side = scale(16);
			control_marks::chevron(g, {geo.folder - scale(20) - side/2, cy - side/2, unsigned(side), unsigned(side)},
				surface, muted);
		}
		const int x = geo.folder, h = scale(10);
		g.typeface(small);
		rect(x,cy-h/2,scale(15),h,muted,false);
		rect(x,cy-h/2-scale(2),scale(7),scale(2),muted);
		text(x+scale(22),cy,geo.format-geo.folder-scale(25),r.folder,hover ? field : fg,true);
		if(conf.col_format) text(geo.format,cy,geo.size-geo.format,to_wstring(r.format),fg,false,false,true);
		text(geo.size,cy,geo.end-geo.size,to_wstring(r.size),fg,false,true);
	}
	if(API::focus_window() == table) g.rectangle(false,theme::nimbus);
}

void GUI::select_view(const std::set<std::wstring> &keys)
{
	if(loading_cached_items || erasing_rows || removing_items) return;
	auto block = lbq.events().selected.connect_front([](const nana::arg_listbox &arg) { arg.stop_propagation(); });
	lbq.auto_draw(false);
	std::wstring anchor;
	for(size_t cat = 0; cat < lbq.size_categ(); ++cat)
		for(auto item : lbq.at(cat))
		{
			const auto &url = item.value<lbqval_t>().url;
			bool select = keys.contains(url);
			if(select && (anchor.empty() || url == qurl)) anchor = url;
			if(select != item.selected()) item.select(select);
		}
	lbq.events().selected.remove(block);
	lbq.auto_draw(true);
	if(!anchor.empty() && bottoms.contains(anchor))
	{
		last_selected = anchor;
		outbox.current(anchor);
		bottoms.show(anchor);
	}
	update_queue_options_caption();
	update_download_controls();
	rebuild_view(true);
	table.focus();
}

void GUI::table_click(const nana::arg_mouse &arg)
{
	if(loading_cached_items || erasing_rows || removing_items || queue_menu_open) return;
	table.focus();
	const auto pos = arg.pos;
	const geometry geo(table.size().width - (table_scroll.visible() ? scale(15) : 0), conf.col_format);
	if(pos.y < geo.header)
	{
		if(pos.x < scale(40) && arg.button == nana::mouse::left_button)
		{
			if(!editing.empty() && editing.size() == view_rows.size()) select_view({});
			else table_key(VK_SELECT);
		}
		return;
	}
	const size_t n = scroll.offset + (pos.y - geo.header) / geo.row;
	if(n >= view_lines.size()) return;
	const auto line = view_lines[n];
	const auto row = view_rows[line.index];
	auto keys = editing;
	if(line.heading)
	{
		if(pos.x < scale(40))
		{
			for(const auto &r : view_rows)
				if(r.folder == row.folder)
				{
					if(line.selected == line.count) keys.erase(r.key);
					else keys.insert(r.key);
				}
			select_view(keys);
		}
		else
		{
			if(!folded.erase(row.folder)) folded.insert(row.folder);
			rebuild_view(true);
		}
		return;
	}
	if(arg.button == nana::mouse::right_button)
	{
		if(!row.selected) select_view({row.key});
		queue_pop_menu(table.pos().x + pos.x, table.pos().y + pos.y);
		return;
	}
	if(arg.button != nana::mouse::left_button) return;
	if(!arg.ctrl && !arg.shift && pos.x >= geo.output && pos.x < geo.format)
	{
		if(row.editable) quick_edit(row.key, pos.x >= geo.folder, pos);
		else warn_locked(row.key);
		return;
	}
	if(arg.shift && !range_anchor.empty())
	{
		if(!arg.ctrl) keys.clear();
		auto start = std::find_if(view_lines.begin(),view_lines.end(),[&](const auto &l)
			{ return !l.heading && view_rows[l.index].key == range_anchor; });
		auto from = start == view_lines.end() ? n : static_cast<size_t>(start-view_lines.begin());
		for(size_t j = std::min(n,from); j <= std::max(n,from); ++j)
			if(!view_lines[j].heading) keys.insert(view_rows[view_lines[j].index].key);
	}
	else
	{
		range_anchor = row.key;
		if(arg.ctrl || pos.x < scale(40))
		{
			if(!keys.erase(row.key)) keys.insert(row.key);
		}
		else keys = {row.key};
	}
	select_view(keys);
}

bool GUI::table_key(WPARAM key)
{
	if(view_rows.empty()) return false;
	if(key == VK_SELECT)
	{
		std::set<std::wstring> keys;
		for(const auto &r : view_rows) keys.insert(r.key);
		select_view(keys);
		return true;
	}
	if((key == VK_F3 || key == VK_F4) && editing.size() == 1)
	{
		auto id = *editing.begin();
		quick_edit(id,key==VK_F4,{scale(60),scale(50)});
		return true;
	}
	if(key != VK_DOWN && key != VK_UP && key != VK_HOME && key != VK_END) return false;
	bool forward = key == VK_DOWN || key == VK_HOME;
	int start = forward ? 0 : static_cast<int>(view_lines.size())-1;
	if(key == VK_UP || key == VK_DOWN)
		for(int j = start; j >= 0 && j < static_cast<int>(view_lines.size()); j += forward ? 1 : -1)
			if(!view_lines[j].heading && view_rows[view_lines[j].index].selected)
				start = j + (forward ? 1 : -1);
	for(int j = start; j >= 0 && j < static_cast<int>(view_lines.size()); j += forward ? 1 : -1)
		if(!view_lines[j].heading)
		{
			auto keys = (GetAsyncKeyState(VK_SHIFT) & 0x8000) ? editing : std::set<std::wstring>{};
			range_anchor = view_rows[view_lines[j].index].key;
			keys.insert(range_anchor);
			select_view(keys);
			if(j < scroll.offset) scroll_to(j);
			else if(j >= scroll.offset+scroll.page) scroll_to(j+1-scroll.page);
			nana::API::refresh_window(table);
			break;
		}
	return true;
}

void GUI::quick_edit(const std::wstring &key, bool folder, nana::point pos)
{
	if(!bottoms.contains(key)) return;
	if(conf.common_dl_options)
	{
		::widgets::msgbox message {*this, l10n::tr("Shared download options")};
		message.icon(MB_ICONINFORMATION) << l10n::tr("Enable 'Each queue item has its own download options' in Settings to edit individual rows.");
		message();
		return;
	}
	::widgets::Menu menu;
	menu.item_pixels(27);
	queue_view::changes patch;
	bool browse = false, streams = false;
	for(const auto &row : view_rows)
		if(row.key == key && !row.editable) return;
	auto &job = bottoms.at(key);
	if(folder)
	{
		menu.append(l10n::tr("Browse..."), [&](auto) { browse = true; });
		menu.append(l10n::tr("Default (Downloads)"), [&](auto) { patch.folder = util::get_sys_folder(FOLDERID_Downloads); });
		std::set<fs::path> paths = {conf.outpath.lexically_normal()};
		for(const auto &row : view_rows) paths.insert(row.folder);
		for(const auto &p : conf.outpaths) paths.insert(fs::path(p).lexically_normal());
		menu.append_splitter();
		for(const auto &dir : paths)
			if(!dir.empty())
				menu.append(nana::to_utf8(dir.wstring()), [&,dir](auto) { patch.folder = dir.wstring(); })
					.checked(dir == job.outpath.lexically_normal());
		menu.max_pixels(scale(450));
	}
	else
	{
		for(auto height : heights)
			menu.append(l10n::tr("Video  ·  ") + (height && height != best_available ? std::string(l10n::tr("max ")) : std::string{}) + height_name(height),
				[&,height](auto) { patch.mode = 0; patch.height = height; })
				.checked(!job.use_strfmt && job.mode == output_mode::video && job.max_height == height);
		menu.append_splitter();
		for(unsigned i = 1; i < std::size(mode_names); ++i)
			menu.append(mode_names[i], [&,i](auto) { patch.mode = i; })
				.checked(!job.use_strfmt && static_cast<unsigned>(job.mode) == i);
		menu.append_splitter();
		menu.append(l10n::tr("Select formats..."), [&](auto) { streams = true; })
			.enabled(job.queue_info_ready && !job.vidinfo.empty());
	}
	queue_menu_open = true;
	menu.popup_await(table, pos.x, pos.y);
	queue_menu_open = false;
	if(!bottoms.contains(key)) return;
	if(streams)
	{
		select_view({key});
		fm_formats();
		update_queue_size();
		return;
	}
	if(browse)
	{
		nana::folderbox picker {*this, bottoms.at(key).outpath};
		picker.allow_multi_select(false);
		picker.title(l10n::tr("Choose destination for this item"));
		auto paths = picker();
		if(!paths.empty()) patch.folder = util::to_relative_path(paths.front()).wstring();
	}
	if(!patch.empty()) commit_edits({key}, patch);
}

void GUI::commit_edits(const std::set<std::wstring> &keys, const queue_view::changes &patch)
{
	if(loading_cached_items || erasing_rows || removing_items || conf.common_dl_options || patch.empty()) return;
	if(patch.folder)
	{
		std::error_code ec;
		if(!fs::is_directory(*patch.folder, ec))
		{
			::widgets::msgbox message {*this, l10n::tr("Choose another folder")};
			message.icon(MB_ICONWARNING) << l10n::tr("The destination is unavailable. No settings have changed.");
			message();
			return;
		}
	}
	bool changed = false;
	for(const auto &key : keys)
	{
		auto item = lbq.item_from_value(key);
		if(item == lbq.empty_item || !queue_options_editable(item)) continue;
		auto &job = bottoms.at(key);
		if(job.pending_start) continue;
		auto edit = patch;
		if(!edit.mode && !includes_video(job.mode))
		{
			edit.height.reset();
			edit.container.reset();
		}
		if((job.use_strfmt && !edit.mode && !edit.height) || job.using_custom_fmt()) edit.container.reset();
		if(edit.empty()) continue;
		edit.apply(job);
		changed = true;
	}
	if(!changed) return;
	if(patch.folder)
	{
		if(!conf.outpath.empty()) conf.outpaths.insert(conf.outpath);
		conf.outpath = *patch.folder;
		folded.erase(conf.outpath.lexically_normal().wstring());
	}
	if(patch.mode) conf.mode = static_cast<output_mode>(*patch.mode);
	if(bottoms.contains(qurl)) bottoms.show(qurl);
	update_queue_size();
	queue_save_data();
	select_view(keys.size() == 1 ? keys : std::set<std::wstring>{});
}
