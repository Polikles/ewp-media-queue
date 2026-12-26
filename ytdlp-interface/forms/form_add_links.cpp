#include "../gui.hpp"
#include "../intake.hpp"
#include <fstream>
#include <nana/gui/filebox.hpp>


void GUI::add_external_link(const std::wstring &url)
{
	// Return from WM_COPYDATA / WM_SETFOCUS before opening a modal dialog.
	if(!engine_install.valid() && playlists::youtube(url).list_id.empty())
	{
		add_url(url);
		rebuild_view(true);
	}
	else
	{
		if(!pending_review_links.empty()) pending_review_links += L'\n';
		pending_review_links += url;
	}
}


void GUI::fm_add_links(std::wstring text)
{
	using namespace nana;
	using ::widgets::theme;
	if(g_exiting || loading_cached_items || removing_items || adding_links || engine_install.valid())
		return;
	adding_links = true;
	struct reset_flag
	{
		bool &flag;
		~reset_flag() { flag = false; }
	} reset_on_close {adding_links};

	themed_form fm {nullptr, *this, {}, appear::decorate<appear::minimize, appear::sizable>{}};
	fm.center(680, 525);
	fm.caption(title + l10n::tr(" - Add links"));
	fm.snap(conf.cbsnap);
	fm.bgcolor(theme::fmbg);
	fm.div(R"(vert margin=18
		<weight=30 <hint> <weight=12> <import weight=128>> <weight=10>
		<links> <weight=10> <count weight=22> <weight=5> <issues weight=56> <weight=14>
		<weight=28 <location weight=80> <weight=10> <folder> <weight=10> <browse weight=94> <weight=10> <reset weight=86>> <weight=14>
		<weight=28 <format weight=80> <weight=10> <mode weight=216> <> <height_label weight=100> <weight=10> <video_height weight=150>> <weight=10>
		<weight=28 <file_label weight=80> <weight=10> <file weight=216> <> <quality_label weight=110> <weight=10> <quality weight=150>> <weight=12>
		<weight=26 <subs weight=185> <embed weight=175> <>> <weight=15>
		<weight=34 <status> <weight=10> <add weight=148> <weight=10> <cancel weight=98>>
	)");

	const auto &source = bottoms.current();
	const bool shared = conf.common_dl_options && lbq.item_count();
	auto folder = conf.outpath;
	::widgets::Textbox links {fm}, issues {fm};
	::widgets::Label hint {fm, l10n::tr("One link per line or comma + space. # starts a comment line.")},
		count {fm, ""}, location {fm, "Folder"}, format {fm, l10n::tr("Output")}, height_label {fm, l10n::tr("Max height")},
		status {fm, shared ? l10n::tr("Using shared queue options") : l10n::tr("Downloads wait for Start")};
	::widgets::Button import_file {fm, l10n::tr("Import TXT...")}, browse {fm, l10n::tr("Browse...")}, reset {fm, l10n::tr("Default")},
		add {fm, l10n::tr("Add to queue")}, cancel {fm, l10n::tr("Cancel")};
	::widgets::path_label destination {fm, &folder};
	::widgets::Combox mode {fm}, height {fm}, file {fm}, quality {fm};
	::widgets::Label file_label {fm, l10n::tr("Container")}, quality_label {fm, l10n::tr("MP3 quality")};
	fm["file_label"] << file_label;
	fm["quality_label"] << quality_label;
	fm["file"] << file;
	fm["quality"] << quality;
	::widgets::cbox subs {fm, l10n::tr("Save subtitle files")}, embed {fm, l10n::tr("Embed subtitles")};
	fm["hint"] << hint;
	fm["import"] << import_file;
	fm["links"] << links;
	fm["count"] << count;
	fm["issues"] << issues;
	fm["location"] << location;
	fm["folder"] << destination;
	fm["browse"] << browse;
	fm["reset"] << reset;
	fm["format"] << format;
	fm["mode"] << mode;
	fm["height_label"] << height_label;
	fm["video_height"] << height;
	fm["subs"] << subs;
	fm["embed"] << embed;
	fm["status"] << status;
	fm["add"] << add;
	fm["cancel"] << cancel;

	const paint::font body {::widgets::queue_font, 10, {500}};
	for(auto label : {&hint, &count, &location, &format, &height_label, &status, &file_label, &quality_label})
	{
		label->typeface(body);
		label->text_align(align::left, align_v::center);
	}
	for(auto box : {&mode, &height, &file, &quality}) box->typeface(body);
	for(auto option : {&subs, &embed}) option->typeface(body);
	destination.typeface(body);
	add.primary(true);
	links.multi_lines(true);
	links.line_wrapped(false);
	issues.editable(false);
	issues.multi_lines(true);
	mode.editable(false);
	height.editable(false);
	file.editable(false);
	quality.editable(false);
	for(auto name : containers) file.push_back(name);
	for(auto name : qualities) quality.push_back(name);
	file.option(source.container);
	quality.option(source.quality);
	height.tooltip(l10n::tr("A limit never upscales video. Best available ignores the preferred height."));
	file.tooltip(l10n::tr("MP4 and MKV remux the movie without resizing it. Automatic lets yt-dlp choose, including WebM."));
	mode.tooltip(l10n::tr("Video + audio saves a movie with sound and a separate audio file."));
	for(auto name : mode_names) mode.push_back(name);
	for(auto h : heights) height.push_back(height_name(h));
	mode.option(static_cast<size_t>(shared ? source.mode : conf.mode));
	auto current_height = std::find(heights.begin(), heights.end(), source.max_height);
	height.option(current_height == heights.end() ? 0 : current_height - heights.begin());
	subs.check(source.save_subs);
	embed.check(source.cbsubs);
	mode.enabled(!shared);
	browse.enabled(!shared);
	reset.enabled(!shared);
	auto sync = [&]
	{
		auto selected = static_cast<output_mode>(mode.option());
		height.enabled(!shared && includes_video(selected));
		file.enabled(!shared && includes_video(selected));
		quality.enabled(!shared && (selected == output_mode::mp3 || selected == output_mode::video_mp3 ||
			selected == output_mode::video_original));
		subs.enabled(!shared && selected != output_mode::subtitles);
		embed.enabled(!shared && includes_video(selected));
	};
	mode.events().selected(sync);
	sync();

	auto parse = [&]
	{
		return intake::parse(links.caption_wstring(), [&](const std::wstring &url) { return bottoms.contains(url); }, l10n::tr);
	};
	auto review = [&]
	{
		const auto result = parse();
		count.caption(std::to_string(result.urls.size()) + l10n::tr(" ready to inspect, ") +
			std::to_string(result.issues.size()) + l10n::tr(" skipped"));
		std::wstring lines;
		for(const auto &issue : result.issues) lines += issue + L"\n";
		issues.caption(lines);
		const bool has_playlist = std::any_of(result.urls.begin(), result.urls.end(),
			[](const auto &url) { return !playlists::youtube(url).list_id.empty(); });
		add.caption(has_playlist ? l10n::tr("Review playlists...") : l10n::tr("Add to queue"));
		add.enable(!result.urls.empty());
	};
	links.events().text_changed(review);
	if(!text.empty()) links.caption(text);
	review();
	auto error = [&](const char *message)
	{
		::widgets::msgbox box {fm, l10n::tr("Add links")};
		box.icon(nana::msgbox::icon_warning);
		(box << message)();
	};
	import_file.events().click([&]
	{
		nana::filebox picker {fm, true};
		picker.allow_multi_select(false);
		picker.add_filter(l10n::tr("UTF-8 text files"), "*.txt");
		picker.title(l10n::tr("Import media links"));
		auto paths = picker();
		if(paths.empty()) return;
		std::ifstream input {paths.front(), std::ios::binary};
		if(!input) return error(l10n::tr("Could not open this text file."));
		std::string data {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
		if(data.starts_with("\xEF\xBB\xBF")) data.erase(0, 3);
		if(input.bad() || data.find('\0') != std::string::npos || !is_utf8(data))
			return error(l10n::tr("Could not read the file as UTF-8 text."));
		auto existing = links.caption_wstring();
		if(!existing.empty()) existing += L'\n';
		links.caption(existing + to_wstring(data));
		review();
	});

	auto choose = [&]
	{
		if(shared) return;
		nana::folderbox picker {fm, folder};
		picker.allow_multi_select(false);
		auto paths = picker();
		if(paths.empty()) return;
		folder = util::to_relative_path(paths.front());
		destination.update_caption();
	};
	browse.events().click(choose);
	destination.events().click(choose);
	reset.tooltip(l10n::tr("Use this Windows user's Downloads folder."));
	reset.events().click([&]
	{
		folder = util::get_sys_folder(FOLDERID_Downloads);
		destination.update_caption();
	});

	cancel.events().click([&] { fm.close(); });
	add.events().click([&]
	{
		const auto result = parse();
		if(result.urls.empty() || loading_cached_items || removing_items)
			return review();
		std::error_code ec;
		if(!fs::is_directory(folder, ec))
			return error(l10n::tr("Choose an existing download folder."));
		playlists::keys taken;
		for(const auto &[url, item] : bottoms)
			taken.insert(playlists::key(url));
		std::vector<playlists::job> jobs;
		size_t overlaps = 0;
		for(const auto &url : result.urls)
		{
			const auto link = playlists::youtube(url);
			if(link.list_id.empty())
			{
				if(taken.insert(playlists::key(url)).second)
					jobs.push_back({url, {}});
				else ++overlaps;
				continue;
			}
			const auto first = jobs.size();
			if(!fm_playlist_intake(fm, url, link, taken, jobs, result.urls.size() > 1) || g_exiting)
				return;
			for(size_t i = first; i < jobs.size(); ++i)
				taken.insert(jobs[i].url);
		}
		if(jobs.empty())
			return error(l10n::tr("No new videos to add. Check the selection and links already in the queue."));
		if(loading_cached_items || removing_items)
			return error(l10n::tr("The queue is changing. Please try again."));
		if(overlaps)
		{
			::widgets::msgbox box {fm, l10n::tr("Duplicate videos")};
			(box << std::to_string(overlaps) << l10n::tr(" repeated video link(s) skipped in this batch."))();
		}
		const auto output = static_cast<output_mode>(mode.option());
		const batch_options options {folder, output, heights.at(height.option()),
			subs.checked() && output != output_mode::subtitles, embed.checked() && includes_video(output),
			static_cast<unsigned>(file.option()), static_cast<unsigned>(quality.option())};
		if(!shared)
		{
			if(!conf.outpath.empty()) conf.outpaths.insert(conf.outpath);
			conf.outpath = folder;
			conf.mode = output;
		}
		// Publish the new rows before waiting for any inspection result or timer tick.
		status.caption(l10n::tr("Adding ") + std::to_string(jobs.size()) + l10n::tr(" to the queue..."));
		add.enable(false);
		api::refresh_window(status);
		api::update_window(fm, true);
		lbq.auto_draw(false);
		for(const auto &job : jobs)
			add_url(job.url, false, false, 0, false, shared ? nullptr : &options, job.source);
		lbq.auto_draw(true);
		adjust_lbq_headers();
		queue_save();
		rebuild_view(true);
		fm.close();
	});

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
	links.focus();
	fm.modality();
}
