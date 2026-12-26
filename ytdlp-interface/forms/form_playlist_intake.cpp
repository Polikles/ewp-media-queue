#include "../gui.hpp"
#include "../diagnostics.hpp"
#include <future>


// Opened from Add links. Only the caller commits jobs, after every link has
// been reviewed. Closing the window discards the entire proposed batch.
bool GUI::fm_playlist_intake(nana::window parent, const std::wstring &url, const playlists::link &link,
	const playlists::keys &taken, std::vector<playlists::job> &jobs, bool mixed)
{
	using namespace nana;
	using ::widgets::theme;
	const bool linked = !link.video_id.empty();
	const auto single = playlists::watch(link.video_id);
	const bool duplicate = linked && taken.contains(single);
	bool accepted = false;
	themed_form fm {nullptr, parent, {}, appear::decorate<appear::minimize, appear::sizable>{}};
	fm.center(760, 466);
	fm.caption(title + l10n::tr(" - YouTube playlist"));
	fm.snap(conf.cbsnap);
	fm.bgcolor(theme::fmbg);
	fm.div(R"(vert margin=18
		<heading weight=26> <weight=6> <hint weight=24> <weight=10>
		<videos> <weight=10> <status weight=25> <weight=12>
		<weight=34 <one weight=153> <weight=10> <all_items weight=157> <weight=10>
			<chosen weight=181> <> <skip_link weight=103> <weight=10> <back weight=85>>
	)");

	::widgets::Label heading {fm, l10n::tr("YouTube playlist")}, hint {fm, l10n::tr("Check the videos to add as separate queue items.")},
		status {fm, l10n::tr("You can go back while the playlist loads.")};
	::widgets::Listbox videos {fm, nullptr, true};
	::widgets::Button one {fm, l10n::tr("This video only")}, all {fm, l10n::tr("Entire playlist")},
		chosen {fm, l10n::tr("Use selected (0)")}, skip {fm, l10n::tr("Skip link")}, back {fm, l10n::tr("Back")};
	fm["heading"] << heading;
	fm["hint"] << hint;
	fm["videos"] << videos;
	fm["status"] << status;
	fm["one"] << one;
	fm["all_items"] << all;
	fm["chosen"] << chosen;
	fm["skip_link"] << skip;
	fm["back"] << back;
	fm.get_place().field_display("one", linked);
	fm.get_place().field_display("skip_link", mixed);
	for(auto label : {&heading, &hint, &status})
		label->text_align(align::left, align_v::center);
	heading.caption(l10n::tr(L"Playlist ") + link.list_id);
	if(linked)
		hint.caption(duplicate ? l10n::tr("The linked video is already in the queue or this batch.") :
			l10n::tr("Choose the linked video, all available videos or check individual rows."));
	one.enabled(!duplicate);
	all.enabled(false);
	chosen.enabled(false);
	videos.sortable(false);
	videos.checkable(true);
	videos.enable_single(true, false);
	videos.hilight_checked(true);
	videos.scheme().item_height_ex = 9;
	videos.column_movable(false);
	videos.append_header("", dpi_scale(28));
	videos.append_header("#", dpi_scale(54));
	videos.append_header(l10n::tr("Video title"), dpi_scale(463));
	videos.append_header(l10n::tr("Status"), dpi_scale(146));
	videos.events().resized([&]
	{
		const auto fixed = dpi_scale(28 + 54 + 146 + 30);
		if(videos.size().width > fixed)
			videos.column_at(2).width(videos.size().width - fixed);
	});

	std::wstring command = L"\"" + conf.ytdlp_path.wstring() +
		L"\" --ignore-config --no-warnings --skip-download --yes-playlist --flat-playlist -J ";
	if(conf.cb_proxy && !conf.proxy.empty()) command += L"--proxy " + conf.proxy + L" ";
	if(conf.com_cookies)
		command += L"--cookies-from-browser " + com_cookies_options[conf.com_cookies] + to_wstring(conf.cookie_options) + L" ";
	else if(conf.cb_cookies && !conf.cookies_path.empty())
		command += L"--cookies \"" + conf.cookies_path.wstring() + L"\" ";
	command += L"-- \"" + url + L"\"";

	playlists::listing list;
	auto problem = diagnostics::unknown;
	std::atomic_bool reading {true};
	auto task = std::async(std::launch::async, [&]
	{
		auto output = util::run_piped_process(command, &reading);
		auto result = reading ? playlists::read(output, taken) : playlists::listing{};
		if(result.entries.empty()) problem = diagnostics::classify(output);
		return result;
	});
	// Dim only the list so Back, Skip and This video only stay usable.
	paint::image gear;
	const auto module = GetModuleHandleW(nullptr);
	if(auto resource = FindResourceW(module, MAKEINTRESOURCEW(219), RT_RCDATA))
		if(auto data = LoadResource(module, resource))
			gear.open(LockResource(data), SizeofResource(module, resource));
	const paint::font wait_title {::widgets::queue_font, 16, {600}};
	const paint::font wait_text {::widgets::queue_font, 10, {500}};
	const auto since = std::chrono::steady_clock::now();
	BOOL animate = TRUE;
	SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animate, 0);
	bool busy = true;
	drawing overlay {videos};
	overlay.draw([&](paint::graphics &g)
	{
		if(!busy || !g.width() || !g.height()) return;
		const int cx = int(g.width()) / 2, cy = int(g.height()) / 2;
		const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
			std::chrono::steady_clock::now() - since).count();
		const int frame = animate ? int(elapsed / 50 % 72) : 0;
		const unsigned side = dpi_scale(58);
		g.blend(rectangle {g.size()}, theme::is_dark() ? color {"#101e2d"} : color {"#f3f8fa"}, .82);
		if(!gear.empty())
			gear.stretch({frame % 9 * 96, frame / 9 * 96, 96, 96}, g,
				{cx - int(side)/2, cy - int(side), side, side});
		auto center = [&](const std::string &text, int y, const paint::font &font)
		{
			g.typeface(font);
			const int width = g.text_extent_size(text).width;
			g.string({cx - width/2, y}, text, theme::is_dark() ? color {"#e6f4fa"} : color {"#13273b"});
		};
		const auto previous = g.typeface();
		center(l10n::tr("Please wait"), cy + dpi_scale(6), wait_title);
		center(l10n::tr("Reading playlist with yt-dlp..."), cy + dpi_scale(38), wait_text);
		g.typeface(previous);
	});
	timer poll;
	poll.interval(std::chrono::milliseconds {animate ? 50 : 100});
	poll.elapse([&]
	{
		if(!task.valid()) return;
		if(task.wait_for(std::chrono::seconds {0}) != std::future_status::ready)
		{
			if(animate) api::refresh_window(videos);
			return;
		}
		poll.stop();
		busy = false;
		api::refresh_window(videos);
		try { list = task.get(); }
		catch(const std::exception &) { list = {}; }
		if(list.entries.empty())
		{
			status.caption(problem.code == diagnostics::unknown.code ?
				l10n::tr("No playlist entries found. Check the link, access and yt-dlp, or go back to try again.") : l10n::tr(problem.hint));
			return;
		}
		if(!list.title.empty()) heading.caption(list.title);
		size_t available = 0;
		videos.auto_draw(false);
		for(const auto &row : list.entries)
		{
			const bool is_linked = linked && row.id == link.video_id;
			videos.at(0).append({"", std::to_string(row.position), row.title,
				row.available() ? (is_linked ? l10n::tr("Linked video") : l10n::tr("Ready")) : row.reason});
			if(row.available()) ++available;
		}
		videos.auto_draw(true);
		all.enabled(available != 0);
		status.caption(std::to_string(available) + l10n::tr(" available, ") +
			std::to_string(list.entries.size() - available) + l10n::tr(" skipped. Each video gets its own queue row."));
	});

	videos.events().selected([&](const arg_listbox &arg)
	{
		if(arg.item.selected())
			arg.item.check(!arg.item.checked()).select(false);
	});
	videos.events().checked([&](const arg_listbox &arg)
	{
		if(arg.item.checked() && !list.entries.at(arg.item.pos().item).available())
		{
			arg.item.check(false);
			return;
		}
		const auto count = videos.checked().size();
		chosen.enabled(count != 0);
		chosen.caption(l10n::tr("Use selected (") + std::to_string(count) + ")");
	});

	auto finish = [&]
	{
		accepted = true;
		fm.close();
	};
	one.events().click([&]
	{
		size_t position = link.index;
		for(const auto &row : list.entries)
			if(row.id == link.video_id) { position = row.position; break; }
		jobs.push_back({single, {url, position}});
		finish();
	});
	auto select = [&](bool entire)
	{
		const auto before = jobs.size();
		for(size_t i = 0; i < list.entries.size(); ++i)
		{
			const auto &row = list.entries[i];
			if(row.available() && (entire || videos.at(0).at(i).checked()))
				jobs.push_back({playlists::watch(row.id), {url, row.position}});
		}
		if(jobs.size() != before) finish();
	};
	all.events().click([&] { select(true); });
	chosen.events().click([&] { select(false); });
	skip.events().click(finish);
	back.events().click([&] { fm.close(); });
	fm.events().unload([&]
	{
		poll.stop();
		busy = false;
		reading = false;
	});
	fm.theme_callback([&](bool)
	{
		fm.bgcolor(theme::fmbg);
		fm.refresh_widgets();
		videos.refresh_theme();
		return false;
	});
	if(conf.cbtheme == 2) fm.system_theme(true);
	else fm.dark_theme(conf.cbtheme == 0);
	api::track_window_size(fm, fm.size(), false);
	fm.collocate();
	poll.start();
	fm.modality();
	return accepted;
}
