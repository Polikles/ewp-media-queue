#include "../control_marks.hpp"
#include "../gui.hpp"
#include <regex>
#include <nana/gui/filebox.hpp>
#include <nana/system/platform.hpp>
#include <nana/paint/image_process_selector.hpp>


class about_label : public widgets::Label
{
public:
	about_label(nana::window parent, std::string_view text) : Label {parent, text}
	{
		text_align(nana::align::center, nana::align_v::top);
		format(true);
	}
};

void GUI::fm_settings(bool open_updater)
{
	using widgets::theme;
	static std::string start_page {"ytdlp"};

	themed_form fm {nullptr, *this, {}, appear::decorate<appear::minimize, appear::sizable>{}};
	fm.center(820, 656);
	fm.caption(title + l10n::tr(" - settings"));
	fm.bgcolor(theme::fmbg);
	fm.snap(conf.cbsnap);

	fm.div("vert margin=20 < <tree weight=150> <weight=20> <switchable <ytdlp> <sblock> <queuing> <gui> <updater> <presets> <about>> >");

	fm.subclass_after(WM_KEYDOWN, [&](UINT, WPARAM wparam, LPARAM, LRESULT *)
	{
		if(wparam == 'S')
		{
			if(GetAsyncKeyState(VK_CONTROL) & 0xff00)
				fm.close();
		}
		return true;
	});

	widgets::conf_page ytdlp {fm}, queuing {fm}, gui {fm}, sblock {fm}, about {fm}, presets {fm};
	updater.create(fm);
	make_updater_page(fm);

	std::function<void(void)> update_conf, update_preset_widgets, update_ytdlp_page;

	widgets::conf_tree tree {fm, &fm.get_place()};
	tree.add("yt-dlp", "ytdlp");
	tree.add("SponsorBlock", "sblock");
	tree.add(l10n::tr("Queuing"), "queuing");
	tree.add(l10n::tr("Interface"), "gui");
	tree.add(l10n::tr("Updater"), "updater");
	tree.add(l10n::tr("Config presets"), "presets");
	tree.add(l10n::tr("About"), "about");

	fm["tree"] << tree;
	fm["ytdlp"] << ytdlp.actual_handle();
	fm["sblock"] << sblock.actual_handle();
	fm["queuing"] << queuing.actual_handle();
	fm["gui"] << gui.actual_handle();
	fm["updater"] << updater.actual_handle();
	fm["presets"] << presets.actual_handle();
	fm["about"] << about.actual_handle();

	about.div(R"(vert
		<pnl_header weight=35> <weight=10> <l_about_ver weight=50> <weight=15>
		<about_sep1 weight=3> <weight=20> <libtitle weight=28> <weight=13>
		<weight=28 <l_nana> <weight=20> <l_nana_ver>>
		<weight=28 <l_json> <weight=20> <l_json_ver>>
		<weight=28 <l_jpeg> <weight=20> <l_jpeg_ver>>
		<weight=28 <l_png> <weight=20> <l_png_ver>>
		<weight=28 <l_bit7z> <weight=20> <l_bit7z_ver>> <weight=18>
		<about_sep2 weight=3> <weight=20> <kbtitle weight=28> <weight=13>
		<weight=28 <l_ctrls> <weight=20> <l_settings>>
		<weight=28 <l_ctrlf> <weight=20> <l_formats>>
		<weight=28 <l_ctrlc> <weight=20> <l_copy>>
		<weight=28 <l_ctrltab> <weight=20> <l_view>>
		<weight=28 <l_f2> <weight=20> <l_fname>>
		<weight=28 <l_del> <weight=20> <l_delitem>>
		<weight=28 <l_ctrlnum0> <weight=20> <l_winpos>>
		<weight=28 <l_esc> <weight=20> <l_close>>
	)");

	std::string vertext {ver_tag + " (" + (X64 ? "64-bit)" : "32-bit)") + l10n::tr("  -  Fork of ErrorFlynn/ytdlp-interface") +
		"\n<color=0x url=\"https://github.com/Polikles/ytdlp-interface\">https://github.com/Polikles/ytdlp-interface</>"};
	std::string about_text {""};

	about_label l_about_ver {about, ""};
	nana::panel<true> pnl_header {about.handle()};
	widgets::Separator about_sep1 {about}, about_sep2 {about};
	widgets::Title libtitle {about, l10n::tr("\u2606  Libraries used  \u2606")},
		kbtitle {about, l10n::tr("\u2606  Keyboard shortcuts  \u2606")};
	widgets::Label l_nana {about, "Nana C++ GUI library"}, l_jpeg {about, "libjpeg-turbo"}, l_bit7z {about, "bit7z"},
		l_png {about, "libpng"}, l_json {about, "JSON for Modern C++"}, l_ctrls {about, "Ctrl+S"}, l_ctrlc {about, "Ctrl+C"}, l_ctrlf {about, "Ctrl+F"},
		l_ctrltab {about, "Ctrl+Tab"}, l_f2 {about, "F2"}, l_del {about, "Delete"}, l_esc {about, "Esc"}, l_ctrlnum0 {about, "Ctrl+Num0"};
	widgets::Text l_nana_ver {about, l10n::tr("v1.8 (custom)")}, l_jpeg_ver {about, "v3.1.2"}, l_bit7z_ver {about, "v3.1.3"},
		l_png_ver {about, "v1.6.37"}, l_json_ver {about, "v3.12.0"}, l_settings {about, l10n::tr("Settings")}, l_formats {about, l10n::tr("Formats")},
		l_view {about, l10n::tr("Switch view (queue/output)")}, l_fname {about, l10n::tr("Set file name of queue item")}, l_copy {about, l10n::tr("Copy selected URL(s)")},
		l_delitem {about, l10n::tr("Delete queue item(s)")}, l_close {about, l10n::tr("Close window")}, l_winpos {about, l10n::tr("Reset window size and position")};

	//about["title"] << title;
	about["pnl_header"] << pnl_header;
	about["l_about_ver"] << l_about_ver;
	about["about_sep1"] << about_sep1;
	about["libtitle"] << libtitle;
	about["l_nana"] << l_nana;
	about["l_nana_ver"] << l_nana_ver;
	about["l_json"] << l_json;
	about["l_json_ver"] << l_json_ver;
	about["l_jpeg"] << l_jpeg;
	about["l_jpeg_ver"] << l_jpeg_ver;
	about["l_png"] << l_png;
	about["l_png_ver"] << l_png_ver;
	about["l_bit7z"] << l_bit7z;
	about["l_bit7z_ver"] << l_bit7z_ver;
	about["about_sep2"] << about_sep2;
	about["kbtitle"] << kbtitle;
	about["l_ctrls"] << l_ctrls;
	about["l_settings"] << l_settings;
	about["l_ctrlf"] << l_ctrlf;
	about["l_formats"] << l_formats;
	about["l_ctrlc"] << l_ctrlc;
	about["l_copy"] << l_copy;
	about["l_ctrltab"] << l_ctrltab;
	about["l_view"] << l_view;
	about["l_f2"] << l_f2;
	about["l_fname"] << l_fname;
	about["l_del"] << l_del;
	about["l_delitem"] << l_delitem;
	about["l_esc"] << l_esc;
	about["l_close"] << l_close;
	about["l_ctrlnum0"] << l_ctrlnum0;
	about["l_winpos"] << l_winpos;

	libtitle.format(true);

	nana::drawing {pnl_header}.draw([&](nana::paint::graphics &g)
	{
		using namespace nana;
		g.rectangle(true, theme::fmbg);
		g.typeface(paint::font_info {::widgets::queue_font, 17, {600}});
		const std::string title = "EwP Media Queue";
		const auto extent = g.text_extent_size(title);
		g.string({(int(g.width()) - int(extent.width))/2, (int(g.height()) - int(extent.height))/2},
			title, theme::title_fg);
	});

	widgets::Label l_res {ytdlp, l10n::tr("Preferred resolution:")}, l_vcodec {ytdlp, l10n::tr("Preferred video codec:")}, l_acodec {ytdlp, l10n::tr("Preferred audio codec:")},
		l_video {ytdlp, l10n::tr("Preferred video container:")}, l_audio {ytdlp, l10n::tr("Preferred audio container:")}, l_theme {gui, l10n::tr("Color theme:")}, l_contrast {gui, l10n::tr("Contrast:")},
		l_template {ytdlp, l10n::tr("Output template:")}, l_maxdl {queuing, l10n::tr("Max concurrent downloads:")}, l_playlist {ytdlp, l10n::tr("Playlist indexing:")},
		l_opendlg_origin {gui, l10n::tr("When browsing for the output folder, start in:")}, l_sblock {sblock, ""},
		l_cookies {ytdlp, l10n::tr("Load cookies from browser:")}, l_cookie_options {ytdlp, l10n::tr("Additional options:")},
		l_maxinfo {queuing, l10n::tr("Max parallel inspections:")};

	widgets::path_label l_cookies_path {ytdlp, &conf.cookies_path};
	widgets::Textbox tb_template {ytdlp}, tb_playlist {ytdlp}, tb_proxy {ytdlp}, tb_cookies {ytdlp}, tb_aria {ytdlp};
	// Keep persisted numeric preference IDs stable while showing the new option first.
	const unsigned best_index = static_cast<unsigned>(com_res_options.size() - 1);
	auto resolution_index = [best_index](unsigned value)
	{
		if(value == 0) return best_index;
		return value >= best_index ? 0u : value;
	};
	widgets::Combox com_res {ytdlp}, com_video {ytdlp}, com_audio {ytdlp}, com_vcodec {ytdlp}, com_acodec {ytdlp}, com_cookies {ytdlp};
	widgets::cbox cbfps {ytdlp, l10n::tr("Prefer a higher framerate")}, cbtheme_dark {gui, l10n::tr("Dark")}, cbtheme_light {gui, l10n::tr("Light")},
		cbtheme_system {gui, l10n::tr("System preference")}, cb_lengthyproc {queuing, l10n::tr("Start next item during processing")},
		cb_common {queuing, l10n::tr("Each queue item has its own download options")},
		cb_zeropadding {ytdlp, l10n::tr("Pad the indexed filenames with zeroes")}, cb_playlist_folder {ytdlp, l10n::tr("Put playlists in their own folders")},
		cb_origin_progdir {gui, l10n::tr("Program folder")}, cb_origin_curdir {gui, l10n::tr("Currently selected folder")},
		cb_mark {sblock, l10n::tr("Mark these categories:")}, cb_remove {sblock, l10n::tr("Remove these categories:")}, cb_proxy {ytdlp, l10n::tr("Use this proxy:")},
		cbsnap {gui, l10n::tr("Snap windows to screen edges")}, cbminw {gui, l10n::tr("No minimum width for the main window")},
		cb_premium {ytdlp, l10n::tr("[YouTube] Prefer 1080p Premium when available")},
		cb_android {ytdlp, l10n::tr("[YouTube] Use the Android player client for video extraction")},
		cb_save_errors {queuing, l10n::tr("Keep failed items in the queue after restart")},
		cb_clear_done {queuing, l10n::tr("Automatically remove completed queue entries (always keep files)")},
		cb_formats_fsize_bytes {gui, l10n::tr("Formats window: display file sizes with exact byte value")},
		cb_add_on_focus {queuing, l10n::tr("Add the clipboard URL when the main window gets focus")},
		cb_display_custom_filenames {queuing, l10n::tr("Display any custom file names in the \"Media title\" column")},
		cb_aria {ytdlp, l10n::tr("Tell yt-dlp to download with aria2c  (--downloader aria2c)")}, cb_cookies {ytdlp, l10n::tr("Load cookies from file:")};
	widgets::Separator sep1 {ytdlp}, sep2 {ytdlp}, sep3 {gui}, sep_aria {ytdlp, l10n::tr("aria2c integration")};
	widgets::Button btn_close {fm, l10n::tr("Close")}, btn_default {ytdlp, l10n::tr("Reset to default"), true},
		btn_playlist_default {ytdlp, l10n::tr("Reset to default"), true}, btn_info {ytdlp};
	widgets::Spinbox sb_maxdl {queuing}, sb_maxinfo {queuing};
	widgets::Slider slider {gui};
	widgets::sblock_listbox lbmark {sblock}, lbremove {sblock};
	widgets::Infobox l_info {sblock};
	widgets::Label l_aria_present {ytdlp, ""}, l_aria_options {ytdlp, l10n::tr("Options for aria2c (--downloader-args):")};
	l_aria_present.text_align(nana::align::left, nana::align_v::center);
	nana::picture pic_aria_present {ytdlp};
	pic_aria_present.align(nana::align::center, nana::align_v::center);
	nana::api::effects_bground(pic_aria_present, nana::effects::bground_transparent(0), 0.0);

	ytdlp.div(R"(vert
		<weight=26 <l_res weight=162> <weight=10> <com_res weight=174> <>
			<cbfps weight=218> <btn_info weight=26>> <weight=18>
		<weight=25
			<l_video weight=190> <weight=10> <com_video weight=82> <>
			<l_audio weight=190> <weight=10> <com_audio weight=82>
		> <weight=18>
		<weight=26
			<l_vcodec weight=190> <weight=10> <com_vcodec weight=82> <>
			<l_acodec weight=190> <weight=10> <com_acodec weight=82>
		>
		<spacer_premium weight=18> <row_premium weight=26 <cb_premium>>
		<weight=18> <sep1 weight=3> <weight=18>
		<weight=25 <l_template weight=132> <weight=10> <tb_template> <weight=15> <btn_default weight=140>> <weight=18>
		<weight=25 <l_playlist weight=132> <weight=10> <tb_playlist> <weight=15> <btn_playlist_default weight=140>> <weight=18>
		<weight=25 <cb_zeropadding weight=323> <weight=18> <cb_playlist_folder>>
		<weight=18> <sep2 weight=3> <weight=18>
		<weight=25 <> <cb_proxy weight=125> <weight=10> <tb_proxy weight=468> > <weight=18>
		<weight=25 <l_cookies weight=200> <weight=10> <com_cookies weight=110> <weight=10> <l_cookie_options weight=140> <weight=10> <tb_cookies>>
		<weight=18> <weight=25 <weight=5> <cb_cookies weight=180> <weight=10> <l_cookies_path>>
		<weight=20> <sep_aria weight=3> <weight=20>
		<weight=25 <pic_aria_present weight=25> <aria_spacer weight=5> <l_aria_present>> <weight=18>
		<weight=25 <weight=5> <cb_aria>> <weight=17>
		<weight=25 <l_aria_options weight=283> <weight=10> <tb_aria>>
	)");

	ytdlp["l_res"] << l_res;
	ytdlp["com_res"] << com_res;
	ytdlp["l_vcodec"] << l_vcodec;
	ytdlp["l_acodec"] << l_acodec;
	ytdlp["com_vcodec"] << com_vcodec;
	ytdlp["com_acodec"] << com_acodec;
	ytdlp["cbfps"] << cbfps;
	ytdlp["btn_info"] << btn_info;
	ytdlp["l_video"] << l_video;
	ytdlp["com_video"] << com_video;
	ytdlp["l_audio"] << l_audio;
	ytdlp["com_audio"] << com_audio;
	ytdlp["cb_premium"] << cb_premium;
	ytdlp["cb_android"] << cb_android;
	ytdlp["sep1"] << sep1;
	ytdlp["l_template"] << l_template;
	ytdlp["tb_template"] << tb_template;
	ytdlp["btn_default"] << btn_default;
	ytdlp["l_playlist"] << l_playlist;
	ytdlp["tb_playlist"] << tb_playlist;
	ytdlp["btn_playlist_default"] << btn_playlist_default;
	ytdlp["cb_zeropadding"] << cb_zeropadding;
	ytdlp["cb_playlist_folder"] << cb_playlist_folder;
	ytdlp["sep2"] << sep2;
	ytdlp["cb_proxy"] << cb_proxy;
	ytdlp["tb_proxy"] << tb_proxy;
	ytdlp["l_cookies"] << l_cookies;
	ytdlp["com_cookies"] << com_cookies;
	ytdlp["l_cookie_options"] << l_cookie_options;
	ytdlp["tb_cookies"] << tb_cookies;
	ytdlp["sep_aria"] << sep_aria;
	ytdlp["l_aria_present"] << l_aria_present;
	ytdlp["pic_aria_present"] << pic_aria_present;
	ytdlp["cb_aria"] << cb_aria;
	ytdlp["l_aria_options"] << l_aria_options;
	ytdlp["tb_aria"] << tb_aria;
	ytdlp["cb_cookies"] << cb_cookies;
	ytdlp["l_cookies_path"] << l_cookies_path;

	cb_cookies.events().checked([&]
	{
		if(cb_cookies.checked())
			com_cookies.option(0);
	});

	com_cookies.events().selected([&]
	{
		if(com_cookies.option() != 0)
			cb_cookies.check(false);
	});

	l_cookies_path.events().click([&]
	{
		nana::filebox fb {ytdlp, true};
		if(!conf.cookies_path.empty())
		{
			if(conf.cookies_path.string().find(".\\") == 0)
				fb.init_file(appdir / conf.cookies_path.filename());
			else fb.init_file(conf.cookies_path);
		}
		else fb.init_path(appdir);
		fb.allow_multi_select(false);
		fb.add_filter(l10n::tr("Cookies file"), "*.txt;*.*");
		fb.title(l10n::tr("Locate and select a text file that contains cookies exported from a browser"));
		auto res {fb()};
		if(res.size())
		{
			auto path {res.front()};
			auto fname {path.filename().string()};
			conf.cookies_path = util::to_relative_path(path);
			l_cookies_path.update_caption();
		}
	});

	bool aria_available {};
	nana::drawing {pic_aria_present}.draw([&](nana::paint::graphics &g)
	{
		control_marks::status(g, theme::fmbg, theme::path_link_fg, aria_available);
	});
	update_ytdlp_page = [&]
	{
		std::error_code ec;
		const bool local = fs::exists(conf.ytdlp_path.parent_path() / "aria2c.exe", ec);
		aria_available = local || util::is_file_in_sys_path(L"aria2c.exe");
		l_aria_present.caption(local ? l10n::tr("aria2c.exe found in the yt-dlp folder") :
			aria_available ? l10n::tr("aria2c.exe found on PATH") : l10n::tr("aria2c.exe not found in the yt-dlp folder or on PATH"));
		nana::API::refresh_window(pic_aria_present);
	};

	fm.events().focus([&](const nana::arg_focus &arg)
	{
		if(arg.getting && update_ytdlp_page)
			update_ytdlp_page();
	});

	sblock.div(R"(vert		
		<l_sblock weight=25> <weight=18>
		<weight=25 <cb_mark weight=295> <weight=20> <cb_remove weight=295>> <weight=10>
		<<lbmark> <weight=20> <lbremove>> <weight=20>
		<l_info weight=100>
	)");

	sblock["l_sblock"] << l_sblock;
	sblock["cb_mark"] << cb_mark;
	sblock["cb_remove"] << cb_remove;
	sblock["lbmark"] << lbmark;
	sblock["lbremove"] << lbremove;
	sblock["l_info"] << l_info;

	tb_aria.multi_lines(false);
	tb_aria.padding(0, 5, 0, 5);
	tb_aria.typeface(nana::paint::font_info {::widgets::queue_font, 10, {500}});
	
	tb_proxy.multi_lines(false);
	tb_proxy.padding(0, 5, 0, 5);
	tb_proxy.typeface(nana::paint::font_info {::widgets::queue_font, 10, {500}});

	tb_cookies.padding(4, 5, 0, 5);
	tb_cookies.typeface(nana::paint::font_info {::widgets::queue_font, 10, {500}});
	tb_cookies.multi_lines(false);

	std::string sblock_text {l10n::tr("<color=0x url=\"https://sponsor.ajay.app\">SponsorBlock</> lets users mark or remove segments in YouTube videos")};
	l_sblock.format(true);
	l_sblock.tooltip("https://sponsor.ajay.app");
	l_sblock.text_align(nana::align::center, nana::align_v::center);
	for(const auto &cat : sblock_cats_mark)
	{
		auto key {nana::to_utf8(cat)};
		lbmark.at(0).push_back(sblock_infos[key].first);
		lbmark.at(0).back().value(key);
	}
	for(const auto &cat : sblock_cats_remove)
	{
		auto key {nana::to_utf8(cat)};
		lbremove.at(0).push_back(sblock_infos[key].first);
		lbremove.at(0).back().value(key);
	}
	cb_mark.tooltip(l10n::tr("yt-dlp will create chapters for the segments in these categories\n(this passes <bold>--sponsorblock-mark</> to yt-dlp)"));
	cb_remove.tooltip(l10n::tr("yt-dlp will remove the segments in these categories\n(this passes <bold>--sponsorblock-remove</> to yt-dlp)"));

	size_t hovitem_mark {nana::npos};
	lbmark.events().mouse_move([&](const nana::arg_mouse &arg)
	{
		auto hovered {lbmark.cast({arg.pos.x, arg.pos.y})};
		if(hovered.item != -1 && hovered.item != hovitem_mark)
		{
			hovitem_mark = hovered.item;
			l_info.caption(sblock_infos[lbmark.at(hovered).value<std::string>()].second);
		}
	});
	lbmark.events().mouse_leave([&](const nana::arg_mouse &arg)
	{
		l_info.caption("");
		hovitem_mark = nana::npos;
	});
	lbremove.events().mouse_move([&](const nana::arg_mouse &arg)
	{
		auto hovered {lbremove.cast({arg.pos.x, arg.pos.y})};
		if(hovered.item != -1 && hovered.item != hovitem_mark)
		{
			hovitem_mark = hovered.item;
			l_info.caption(sblock_infos[lbremove.at(hovered).value<std::string>()].second);
		}
	});
	lbremove.events().mouse_leave([&](const nana::arg_mouse &arg)
	{
		l_info.caption("");
		hovitem_mark = nana::npos;
	});

	std::string link_dark {"0xb0c0d0"}, link_light {"0x005642"}, link_hilited_dark {"0xd5e5f5"}, link_hilited_light {"0x003125"};
	bool sblock_hilite {false};
	l_sblock.events().mouse_move([&](const nana::arg_mouse &arg)
	{
		if(l_sblock.cursor() == nana::cursor::hand)
		{
			if(!sblock_hilite)
			{
				sblock_hilite = true;
				l_sblock.caption(std::regex_replace(sblock_text, std::regex {"\\b(0x)"}, theme::is_dark() ? link_hilited_dark : link_hilited_light));
			}
		}
		else if(sblock_hilite)
		{
			sblock_hilite = false;
			l_sblock.caption(std::regex_replace(sblock_text, std::regex {"\\b(0x)"}, theme::is_dark() ? link_dark : link_light));
		}
	});
	l_sblock.events().mouse_leave([&]
	{
		if(sblock_hilite)
		{
			sblock_hilite = false;
			l_sblock.caption(std::regex_replace(sblock_text, std::regex {"\\b(0x)"}, theme::is_dark() ? link_dark : link_light));
		}
	});

	queuing.div(R"(vert		
		<weight=25 <l_maxdl weight=196> <weight=10> <sb_maxdl weight=55> <> <cb_lengthyproc weight=315>> <weight=20>
		<weight=25 <l_maxinfo weight=196> <weight=10> <sb_maxinfo weight=55>> <weight=20>
		<weight=25 <cb_common>> <weight=20>
		<weight=25 <cb_save_errors>> <weight=20>
		<weight=25 <cb_clear_done>> <weight=20>
		<weight=25 <cb_add_on_focus>> <weight=20>
		<weight=25 <cb_display_custom_filenames>>
	)");

	l_maxdl.text_align(nana::align::left, nana::align_v::center);
	l_maxinfo.text_align(nana::align::left, nana::align_v::center);

	queuing["l_maxdl"] << l_maxdl;
	queuing["sb_maxdl"] << sb_maxdl;
	queuing["l_maxinfo"] << l_maxinfo;
	queuing["sb_maxinfo"] << sb_maxinfo;
	queuing["cb_lengthyproc"] << cb_lengthyproc;
	queuing["cb_common"] << cb_common;
	queuing["cb_save_errors"] << cb_save_errors;
	queuing["cb_clear_done"] << cb_clear_done;
	queuing["cb_add_on_focus"] << cb_add_on_focus;
	queuing["cb_display_custom_filenames"] << cb_display_custom_filenames;

	gui.div(R"(vert		
		<weight=28 <language_title weight=116> <weight=12> <language weight=144> <weight=16> <language_hint>> <weight=17>
		<weight=25 <l_theme weight=100> <weight=20> <cbtheme_dark weight=76> <weight=20>
			<cbtheme_light weight=76> <weight=20> <cbtheme_system weight=178> > <weight=20>
		<weight=25 <l_contrast weight=70> <weight=20> <slider> >
		<weight=20>
		<
			weight=25 <switchable weight=230 <cb_custom_dark_theme> <cb_custom_light_theme>>
			<weight=20> <btn_edit_theme weight=155>
		>
		<weight=20> <sep3 weight=3> <weight=20>
		<weight=25 <cbsnap> <>> <weight=20> <weight=25 <cbminw weight=75%> <>> <weight=20>
		<weight=25 <cb_formats_fsize_bytes>> <weight=20>
		<weight=25 <l_opendlg_origin weight=345> <cb_origin_curdir>> <weight=10>
		<weight=25 <opendlg_spacer weight=345> <cb_origin_progdir>> <weight=20>
		<gui_sep1 weight=3> <weight=20>
		<l_token_info weight=90> <weight=20> <tb_token weight=34>
	)");

	widgets::Label language_title {gui, l10n::polish ? "Język aplikacji" : "Language"};
	widgets::Label language_hint {gui, l10n::polish ? "Zmiana po ponownym uruchomieniu" : "Applies after you restart the app"};
	widgets::Combox language {gui};
	language.push_back("English");
	language.push_back("Polski");
	language.option(conf.polish_ui ? 1 : 0);
	language.events().selected([&] { conf.polish_ui = language.option() == 1; });
	gui["language_title"] << language_title;
	gui["language"] << language;
	gui["language_hint"] << language_hint;

	widgets::cbox cb_custom_dark_theme {gui, l10n::tr("Use custom dark color theme")},
		cb_custom_light_theme {gui, l10n::tr("Use custom light color theme")};
	widgets::Button btn_edit_theme {gui, l10n::tr("Edit custom theme"), true};
	btn_edit_theme.events().click([&] { fm_colors(fm); });
	widgets::Separator gui_sep1 {gui, l10n::tr("GitHub access")};
	widgets::Label l_token_info {gui, ""};
	l_token_info.text_align(nana::align::left, nana::align_v::top);
	widgets::Textbox tb_token {gui};
	tb_token.caption(session_github_token);
	tb_token.padding(0, 5, 0, 5);
	tb_token.multi_lines(false);
	tb_token.mask(L'*');
	tb_token.typeface(nana::paint::font_info {::widgets::queue_font, 10, {500}});

	std::string token_info_text {l10n::tr("Public release checks work without an account. Leave this field blank unless you need a "
		"<color=0x url=\"https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/managing-your-personal-access-tokens\">Personal Access Token</> "
		"for FFmpeg and Deno checks on GitHub. It is kept only until you exit. The yt-dlp check always runs without a token.")};
	l_token_info.format(true);
	bool token_info_hilite {false};
	l_token_info.events().mouse_move([&](const nana::arg_mouse &arg)
	{
		if(l_token_info.cursor() == nana::cursor::hand)
		{
			if(!token_info_hilite)
			{
				token_info_hilite = true;
				l_token_info.caption(std::regex_replace(token_info_text, std::regex {"\\b(0x)"}, theme::is_dark() ? link_hilited_dark : link_hilited_light));
				l_token_info.tooltip("https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/managing-your-personal-access-tokens");
			}
		}
		else if(token_info_hilite)
		{
			token_info_hilite = false;
			l_token_info.caption(std::regex_replace(token_info_text, std::regex {"\\b(0x)"}, theme::is_dark() ? link_dark : link_light));
			l_token_info.tooltip("");
		}
	});
	l_token_info.events().mouse_leave([&]
	{
		l_token_info.tooltip("");
		if(token_info_hilite)
		{
			token_info_hilite = false;
			l_token_info.caption(std::regex_replace(token_info_text, std::regex {"\\b(0x)"}, theme::is_dark() ? link_dark : link_light));
		}
	});

	gui["cb_custom_dark_theme"] << cb_custom_dark_theme;
	gui["cb_custom_light_theme"] << cb_custom_light_theme;
	gui["btn_edit_theme"] << btn_edit_theme;
	gui["l_theme"] << l_theme;
	gui["cbtheme_dark"] << cbtheme_dark;
	gui["cbtheme_light"] << cbtheme_light;
	if(system_supports_darkmode())
		gui["cbtheme_system"] << cbtheme_system;
	gui["l_contrast"] << l_contrast;
	gui["slider"] << slider;
	gui["cbsnap"] << cbsnap;
	gui["cbminw"] << cbminw;
	gui["sep3"] << sep3;
	gui["l_opendlg_origin"] << l_opendlg_origin;
	gui["cb_origin_progdir"] << cb_origin_progdir;
	gui["cb_origin_curdir"] << cb_origin_curdir;
	gui["cb_formats_fsize_bytes"] << cb_formats_fsize_bytes;
	gui["gui_sep1"] << gui_sep1;
	gui["l_token_info"] << l_token_info;
	gui["tb_token"] << tb_token;

	presets.div(R"(vert
		<l_pinfo weight=100px> <weight=18> <sep weight=3> <weight=20>
		<weight=25 <l_add weight=160> <weight=10> <tb_add> <weight=11> <btn_add weight=80>> <weight=20>
		<lb_presets> <weight=20>
		<weight=35 <><btn_save weight=100> <weight=20> <btn_load weight=100> <weight=20> <btn_delete weight=110> <weight=20> <btn_rename weight=110> <>>
	)");

	widgets::Label l_pinfo {presets, l10n::tr("<bold>Configuration presets</> are snapshots of the settings found in the first three categories "
		"(yt-dlp, SponsorBlock, Queuing), as well as the ones in the \"Download options\" group in the main window. The \"Save\" button saves the current "
		"settings to the selected preset, and the \"Load\" button loads the selected preset into the current settings.")},
		l_add {presets, l10n::tr("Name for new preset:")};
	widgets::Separator sep_presets {presets};
	widgets::Listbox lb_presets {presets};
	widgets::Textbox tb_add {presets};
	widgets::Button btn_add {presets, l10n::tr("Create"), true}, btn_save {presets, l10n::tr("Save")}, btn_load {presets, l10n::tr("Load")}, btn_delete {presets, l10n::tr("Delete")},
		btn_rename {presets, l10n::tr("Rename")};

	l_pinfo.text_align(nana::align::left, nana::align_v::top);
	l_pinfo.format(true);
	lb_presets.typeface(nana::paint::font_info {::widgets::queue_font, 13, {600}});
	lb_presets.enable_single(true, false);
	lb_presets.show_header(false);
	lb_presets.append_header("", 300);
	lb_presets.column_at(0).text_align(nana::align::center);
	lb_presets.events().resized([&](const nana::arg_resized &arg) { lb_presets.column_at(0).width(arg.width - util::scale(5)); });
	for(auto &el : conf_presets)
	{
		const auto &name {el.first};
		lb_presets.at(0).push_back(name);
		if(conf.equals_preset(el.second))
			lb_presets.at(0).back().select(true);
	}

	lb_presets.events().key_press([&](const nana::arg_keyboard &arg)
	{
		if(arg.key == nana::keyboard::del)
		{
			auto sel {lb_presets.selected()};
			if(!sel.empty())
				btn_delete.events().click.emit({}, btn_delete);
		}
	});

	tb_add.multi_lines(false);
	tb_add.padding(0, 5, 0, 5);
	tb_add.events().key_press([&](const nana::arg_keyboard &arg)
	{
		if(arg.key == nana::keyboard::enter)
			btn_add.events().click.emit({}, btn_add);
	});

	btn_save.enable(false);
	btn_load.enable(false);
	btn_delete.enable(false);
	btn_add.tooltip(l10n::tr("Create a new preset and save the current settings to it."));

	presets["l_pinfo"] << l_pinfo;
	presets["lb_presets"] << lb_presets;
	presets["l_add"] << l_add;
	presets["tb_add"] << tb_add;
	presets["btn_add"] << btn_add;
	presets["sep"] << sep_presets;
	presets["btn_save"] << btn_save;
	presets["btn_load"] << btn_load;
	presets["btn_delete"] << btn_delete;
	presets["btn_rename"] << btn_rename;

	lb_presets.events().selected([&] (const nana::arg_listbox &arg)
	{
		btn_save.enable(false);
		btn_load.enable(false);
		btn_delete.enable(false);
		btn_rename.enable(false);
		if(arg.item.selected())
		{
			if(!conf.equals_preset(conf_presets[arg.item.text(0)]))
			{
				btn_save.enable(true);
				btn_load.enable(true);
			}
			btn_delete.enable(true);
			btn_rename.enable(true);
		}
	});

	btn_add.events().click([&]
	{
		const auto newname {tb_add.caption()};
		for(const auto &el : conf_presets)
			if(el.first == newname)
			{
				(widgets::msgbox {fm, l10n::tr("Duplicate name")}.icon(MB_ICONERROR) << l10n::tr("A preset with the name \"") << newname << l10n::tr("\" already exists."))();
				return;
			}
		if(newname.empty())
		{
			if((widgets::msgbox {fm, l10n::tr("Blank name"), MB_YESNO} << l10n::tr("Are you sure you want to create a preset with a blank name?"))() == IDNO)
				return;
		}
		for(const auto &el : conf_presets)
			if(conf.equals_preset(el.second))
			{
				(widgets::msgbox {fm, l10n::tr("Duplicate preset")}.icon(MB_ICONERROR) << l10n::tr("The preset \"") << el.first << l10n::tr("\" already contains the current settings."))();
				return;
			}
		conf_presets[newname] = conf;
		lb_presets.at(0).push_back(newname);
		lb_presets.at(0).back().select(true);
		tb_add.caption("");
	});

	btn_save.events().click([&]
	{
		const auto sel {lb_presets.selected()};
		if(!sel.empty())
		{
			const auto name {lb_presets.at(sel.front()).text(0)};
			for(const auto &el : conf_presets)
				if(conf.equals_preset(el.second))
				{
					(widgets::msgbox {fm, l10n::tr("Duplicate preset")}.icon(MB_ICONERROR) << l10n::tr("The preset \"") << el.first << l10n::tr("\" already contains the current settings."))();
					return;
				}
			conf_presets[name].from_preset(conf);
			btn_save.enable(false);
			btn_load.enable(false);
		}
	});

	btn_load.events().click([&]
	{
		const auto sel {lb_presets.selected()};
		if(!sel.empty())
		{
			const auto name {lb_presets.at(sel.front()).text(0)};
			if(conf_presets.contains(name))
			{
				conf.from_preset(conf_presets[name]);
				bottoms.current().argset = conf.argset;
				if(update_preset_widgets)
					update_preset_widgets();
				btn_save.enable(false);
				btn_load.enable(false);
			}
		}
	});

	btn_delete.events().click([&]
	{
		const auto sel {lb_presets.selected()};
		if(!sel.empty())
		{
			auto item {lb_presets.at(sel.front())};
			conf_presets.erase(item.text(0));
			lb_presets.erase(item);
		}
	});

	btn_rename.events().click([&]
	{
		const auto sel {lb_presets.selected()};
		if(!sel.empty())
		{
			auto item {lb_presets.at(sel.front())};
			const auto res {input_box(fm, l10n::tr("Rename preset"), l10n::tr("New name for preset:"))};
			if(res.first)
			{
				const auto new_name {res.second}, old_name {item.text(0)};
				for(const auto &el : conf_presets)
					if(el.first == new_name)
					{
						(widgets::msgbox {fm, l10n::tr("Duplicate name")}.icon(MB_ICONERROR) << l10n::tr("A preset with the name \"") << new_name << l10n::tr("\" already exists."))();
						return;
					}
				if(new_name.empty())
					if((widgets::msgbox {fm, l10n::tr("Blank name"), MB_YESNO} << l10n::tr("Are you sure you want to make the preset name blank?"))() == IDNO)
						return;
				item.text(0, new_name);
				auto node {conf_presets.extract(old_name)};
				node.key() = new_name;
				conf_presets.insert(std::move(node));
			}
		}
	});

	update_preset_widgets = [&]
	{
		cb_save_errors.check(true);
		cb_clear_done.check(conf.cb_clear_done);
		cb_add_on_focus.check(conf.cb_add_on_focus);
		cb_display_custom_filenames.check(conf.cb_display_custom_filenames);

		const auto &bottom {bottoms.current()};
		const bool bctemplate {bottom.is_bcplaylist || bottom.is_bcchan};
		auto &output_template {bctemplate ? conf.output_template_bandcamp : conf.output_template};
		tb_template.caption(output_template);
		tb_cookies.caption(conf.cookie_options);
		tb_proxy.caption(conf.proxy);
		tb_playlist.caption(conf.playlist_indexing);

		com_vcodec.option(conf.pref_vcodec);
		com_acodec.option(conf.pref_acodec);
		com_video.option(conf.pref_video);
		com_audio.option(conf.pref_audio);
		com_cookies.option(conf.com_cookies);
		com_res.option(resolution_index(conf.pref_res < com_res_options.size() ? conf.pref_res : 0));
		cbfps.check(conf.pref_fps);
		cb_lengthyproc.check(conf.cb_lengthyproc);
		cb_common.check(!conf.common_dl_options);
		cb_zeropadding.check(conf.cb_zeropadding);
		cb_playlist_folder.check(conf.cb_playlist_folder);
		cb_premium.check(conf.cb_premium);
		cb_proxy.check(conf.cb_proxy);
		cb_cookies.check(conf.cb_cookies);
		cb_aria.check(conf.cb_aria);
		tb_aria.caption(conf.aria_options);

		cb_mark.check(conf.cb_sblock_mark);
		cb_remove.check(conf.cb_sblock_remove);
		lbmark.auto_draw(false);
		lbremove.auto_draw(false);
		for(auto &ip : lbmark.at(0))
			ip.check(false);
		for(auto &ip : lbremove.at(0))
			ip.check(false);
		for(auto i : conf.sblock_mark)
			lbmark.at(0).at(i).check(true);
		for(auto i : conf.sblock_remove)
			lbremove.at(0).at(i).check(true);
		lbmark.auto_draw(true);
		lbremove.auto_draw(true);

		sb_maxdl.value(std::to_string(conf.max_concurrent_downloads));
		sb_maxinfo.value(std::to_string(conf.max_data_threads));

		com_args.caption(conf.argset);
		com_chap.option(conf.com_chap);
		com_rate.option(conf.ratelim_unit);
		bottoms.current().outpath = conf.outpath;
		l_outpath.caption(conf.outpath.u8string());
		bot_showing = true;
		cbsubs.check(conf.cbsubs);
		cbthumb.check(conf.cbthumb);
		cbtime.check(conf.cbtime);
		cbkeyframes.check(conf.cbkeyframes);
		com_mode.option(static_cast<size_t>(conf.mode));
		update_media_controls();
		cbargs.check(conf.cbargs);
		bot_showing = false;

		if(conf.ratelim)
			tbrate.caption(util::format_double(conf.ratelim, 1));
		else tbrate.caption("");

		if(conf.common_dl_options)
		{
			bottoms.propagate_args_options(bottom);
			bottoms.propagate_cb_options(bottom);
			bottoms.propagate_misc_options(bottom);
		}
	};

	cb_formats_fsize_bytes.check(conf.cb_formats_fsize_bytes);

	cb_custom_light_theme.check(conf.cb_custom_light_theme);
	cb_custom_light_theme.events().checked([&]
	{
		conf.cb_custom_light_theme = cb_custom_light_theme.checked();
		slider.events().value_changed.emit({slider}, slider);
	});

	cb_custom_dark_theme.check(conf.cb_custom_dark_theme);
	cb_custom_dark_theme.events().checked([&]
	{
		conf.cb_custom_dark_theme = cb_custom_dark_theme.checked();
		slider.events().value_changed.emit({slider}, slider);
	});

	cbminw.check(conf.cbminw);
	cbminw.events().checked([&]
	{
		conf.cbminw = cbminw.checked();
		if(!conf.cbminw)
		{
			auto sz {nana::api::window_outline_size(*this)};
			if(sz.width < minw)
			{
				sz.width = minw;
				nana::api::window_outline_size(*this, sz);
			}
		}
	});

	cbsnap.check(conf.cbsnap);
	cbsnap.events().checked([&]
	{
		conf.cbsnap = cbsnap.checked();
		fm.snap(conf.cbsnap);
		snap(conf.cbsnap);
	});

	l_opendlg_origin.text_align(nana::align::left, nana::align_v::center);

	btn_info.tooltip(l10n::tr("How yt-dlp chooses a format"));
	nana::drawing {btn_info}.draw([&](nana::paint::graphics &g)
	{
		control_marks::status(g, theme::btn_bg, theme::path_link_fg);
	});
	btn_info.events().click([&]
	{
		fm_settings_info(fm, ytdlp.handle(), com_acodec.pos().y + com_acodec.size().height);
	});
	btn_close.events().click([&] {fm.close(); });

	const auto &bottom {bottoms.current()};
	const bool bctemplate {bottom.is_bcplaylist || bottom.is_bcchan};
	auto &output_template_default {bctemplate ? conf.output_template_default_bandcamp : conf.output_template_default};
	auto &output_template {bctemplate ? conf.output_template_bandcamp : conf.output_template};
	btn_default.tooltip(nana::to_utf8(output_template_default));
	btn_playlist_default.tooltip(nana::to_utf8(conf.playlist_indexing_default));
	tb_template.multi_lines(false);
	tb_template.padding(0, 5, 0, 5);
	tb_template.caption(output_template);
	tb_template.typeface(nana::paint::font_info {::widgets::queue_font, 10, {500}});
	tb_playlist.multi_lines(false);
	tb_playlist.padding(0, 5, 0, 5);
	tb_playlist.typeface(nana::paint::font_info {::widgets::queue_font, 10, {500}});
	if(bctemplate)
	{
		l_playlist.enabled(false);
		tb_playlist.enabled(false);
		btn_playlist_default.enabled(false);
		cb_zeropadding.enabled(false);
	}
	btn_default.events().click([&]
	{
		tb_template.caption(output_template_default);
		output_template = output_template_default;
	});
	btn_playlist_default.events().click([&]
	{
		tb_playlist.caption(conf.playlist_indexing_default);
		conf.playlist_indexing = conf.playlist_indexing_default;
	});

	sb_maxdl.range(1, 10, 1);
	sb_maxinfo.range(1, number_of_processors, 1);

	slider.maximum(30);
	slider.value(conf.contrast * 100);
	slider.events().value_changed([&]
	{
		conf.contrast = static_cast<double>(slider.value()) / 100;
		apply_theme(theme::is_dark());
		fm.bgcolor(theme::fmbg);
		nana::api::refresh_window(gpopt);
		ytdlp.refresh_theme();
		sblock.refresh_theme();
		queuing.refresh_theme();
		gui.refresh_theme();
		updater.refresh_theme();
		tree.refresh_theme();
		nana::api::refresh_window(tree);
	});

	nana::radio_group rg;
	rg.add(cbtheme_dark);
	rg.add(cbtheme_light);
	if(system_supports_darkmode())
		rg.add(cbtheme_system);
	rg.on_checked([&](const nana::arg_checkbox &arg)
	{
		if(arg.widget->checked())
		{
			conf.cbtheme = rg.checked();
			if(conf.cbtheme == 2)
			{
				system_theme(true);
				fm.system_theme(true);
			}
			else
			{
				dark_theme(conf.cbtheme == 0);
				fm.dark_theme(conf.cbtheme == 0);
			}
		}
	});

	if(conf.cbtheme == 2)
	{
		if(system_supports_darkmode())
			cbtheme_system.check(true);
		else conf.cbtheme = 1;
	}
	if(conf.cbtheme == 0) cbtheme_dark.check(true);
	if(conf.cbtheme == 1) cbtheme_light.check(true);

	nana::radio_group rg_origin;
	rg_origin.add(cb_origin_progdir);
	rg_origin.add(cb_origin_curdir);
	if(conf.open_dialog_origin)
		cb_origin_curdir.check(true);
	else cb_origin_progdir.check(true);

	update_conf = [&]
	{
		conf.aria_options = tb_aria.caption();
		conf.pref_res = resolution_index(com_res.option());
		conf.pref_video = com_video.option();
		conf.pref_audio = com_audio.option();
		conf.pref_vcodec = com_vcodec.option();
		conf.pref_acodec = com_acodec.option();
		conf.com_cookies = com_cookies.option();
		conf.pref_fps = cbfps.checked();
		output_template = tb_template.caption_wstring();
		conf.playlist_indexing = tb_playlist.caption_wstring();
		conf.max_concurrent_downloads = sb_maxdl.to_int();
		conf.max_data_threads = sb_maxinfo.to_int();
		conf.cb_lengthyproc = cb_lengthyproc.checked();
		conf.cb_playlist_folder = cb_playlist_folder.checked();
		conf.cb_zeropadding = cb_zeropadding.checked();
		conf.open_dialog_origin = cb_origin_curdir.checked();
		conf.cb_sblock_mark = cb_mark.checked();
		conf.cb_sblock_remove = cb_remove.checked();
		conf.cb_proxy = cb_proxy.checked();
		conf.proxy = tb_proxy.caption_wstring();
		conf.cookie_options = tb_cookies.caption();
		conf.cb_premium = cb_premium.checked();
		conf.cb_save_errors = cb_save_errors.checked();
		conf.cb_clear_done = cb_clear_done.checked();
		conf.cb_formats_fsize_bytes = cb_formats_fsize_bytes.checked();
		conf.cb_add_on_focus = cb_add_on_focus.checked();
		conf.cb_display_custom_filenames = cb_display_custom_filenames.checked();
		conf.cb_aria = cb_aria.checked();
		conf.cb_cookies = cb_cookies.checked();
		session_github_token = tb_token.caption();

		conf.sblock_mark.clear();
		for(auto ip : lbmark.at(0))
			if(ip.checked())
				conf.sblock_mark.push_back(ip.pos().item);

		conf.sblock_remove.clear();
		for(auto ip : lbremove.at(0))
			if(ip.checked())
				conf.sblock_remove.push_back(ip.pos().item);

		if(conf.common_dl_options == cb_common.checked())
		{
			auto &curbot {bottoms.current()};
			if(conf.common_dl_options = !conf.common_dl_options)
			{
				l_outpath.source_path(&conf.outpath);
				bottoms.propagate_cb_options(curbot);
				bottoms.propagate_args_options(curbot);
				bottoms.propagate_misc_options(curbot);
				show_btncopy(false);
			}
			else
			{
				l_outpath.source_path(&curbot.outpath);
				show_btncopy(true);
			}
			std::string cap {l10n::tr("Download options")};
			auto sel {lbq.selected()};
			if(!sel.empty())
				gpopt.caption(conf.common_dl_options ? cap : cap + l10n::tr(" for queue item #") + lbq.at(sel.front()).text(0));
			nana::api::refresh_window(gpopt);
		}

		conf.cb_ffplay = cb_ffplay.checked();

		lb_presets.auto_draw(false);
		for(auto &ip : lb_presets.at(0))
			ip.select(false);
		for(auto &el : conf_presets)
		{
			const auto &name {el.first};
			if(conf.equals_preset(el.second))
			{
				for(auto &ip : lb_presets.at(0))
				{
					if(ip.text(0) == name)
					{
						ip.select(true);
						break;
					}
				}
			}
		}
		lb_presets.auto_draw(true);
	};

	cb_save_errors.enabled(false);
	cb_save_errors.tooltip(l10n::tr("Unfinished downloads are always kept for recovery."));

	cb_premium.tooltip(l10n::tr("This option lets you override your video codec preference, in the case when a video\n"
		"has format 616 available (which has the \"premium\" bitrate). For example, if you're\ndownloading a 1080p video and "
		"you prefer the H264 codec, this option will override\nthat codec preference by requesting format 616 from yt-dlp "
		"(with the argument\n\"-f 616+ba\")."));

	cb_android.tooltip(l10n::tr("Forces yt-dlp to use the Android client for extracting the video by passing\n"
		"\"<bold>--extractor-args youtube:player_client=android</>\". This can be useful\nbecause some formats are only available "
		"to the Android client."
		"\n\nHowever, be aware of the warning from yt-dlp:\n\"<bold>Android client formats are broken and may yield HTTP Error 403</>\""));

	cbfps.tooltip(l10n::tr("If several different formats have the same resolution,\ndownload the one with the highest framerate."));

	cb_lengthyproc.tooltip(l10n::tr("When yt-dlp finishes downloading all the files associated with a queue item,\n"
		"it performs actions on the files referred to as \"post-processing\". These actions\ncan be a number of things, depending "
		"on the context, and on the options used.\n\nSometimes this post-processing phase can take a long time, so this setting\n"
		"makes the program automatically start the next queue item when processing\ntakes longer that 3 seconds."));

	cb_zeropadding.tooltip(l10n::tr("This option pads the index numbers in the filenames of playlist videos\nwith zeroes, when the playlist "
		"contains more than 9 videos. This allows\nthe filenames to be sorted properly when viewed in a file manager (for\nexample, "
		"<bold>\"2 - name\"</> comes after <bold>\"14 - name\"</> in the sort order, but\n<bold>\"02 - name\"</> comes before <bold>\"14 - name\"</>).\n\n"
		"This feature works by automatically editing the \"Playlist indexing\" string\ndefined above, as long as it contains "
		"<bold>\"%(playlist_index)d\"</>.\n\nAn appropriate amount of zeroes is added, according to the size of the\nplaylist "
		"(if it has tens of videos, up to one zero; if it has hundreds of\nvideos, up to two zeroes; etc)."));

	cb_playlist_folder.tooltip(l10n::tr("Put playlist videos in a subfolder of the output folder, using the\nplaylist title as the name of "
		"the subfolder.\n\nThis works by automatically prepending <bold>\"%(playlist_title)s\\\"</> to the\noutput template defined above, "
		"whenever a playlist is downloaded\n\nSince v1.9, this setting also applies to channels and channel tabs.\n\n"
		"Since v2.1, this setting also applies to Bandcamp albums (prepends\n<bold>\"%(artist)s\\%(album)s\\\"</> to the output template)."));

	cb_add_on_focus.tooltip(l10n::tr("If this option is checked, whenever the main window receives the input focus,\nany URL in the clipboard will "
		"be automatically added to the queue (if it's not\nalready there). This only works for a single URL (if you have a multi-line list "
		"of\nURLs, you'll have to add it manually).")
	);

	cb_display_custom_filenames.tooltip(l10n::tr("You can provide a custom file name for a queue item by selecting\n<bold>Set file name for item #</> "
		"from the queue menu, or by pressing <bold>F2</>.\nThis name is \"custom\" because it overrides the output template\ndefined in the settings.\n\n"
		"If you check this option, then if a queue item has a custom file name,\nit will be shown in the \"Media title\" column instead of the media title.")
	);

	const auto res_tip {l10n::tr("Best available prioritizes the highest resolution without a fixed target.\n"
		"Choose none to let yt-dlp use its usual ranking. A queue item's explicit height overrides this preference.")},

		maxdl_tip {l10n::tr("Limit active downloads to 1-10. Start queue runs all ready items. Start selected runs only the selection.\n"
			"Lowering the limit lets active transfers finish before starting more.")},

		template_tip {l10n::tr("The output template tells yt-dlp how to name the downloaded files.\nIt's a powerful way to compose the output "
		"file name, allowing many \ncharacteristics of the downloaded media to be incorporated \ninto the name. To learn how to use it, "
		"see the documentation at \n<bold>https://github.com/yt-dlp/yt-dlp#output-template</>")},

		playlist_tip {l10n::tr("This is a string that the program optionally incorporates into the \noutput template defined above, only when "
		"downloading \nYouTube playlists. It is prepended to the output template string, \nso with default values, the result would "
		"look like this:\n\n<bold>\"%(playlist_index)d - %(title)s.%(ext)s\"</>\n\nThis output template produces filenames that look like this:\n\n"
		"<bold>1 - title.ext\n2 - title.ext\n3 - title.ext</>\n\nLeave blank if you don't want playlist videos to be numbered.")},

		container_tip {l10n::tr("A container format allows multiple data streams to be embedded\ninto a single file. A media container is a file that "
		"can contain multiple \nvideo and/or audio streams. The codec with which the video and \naudio streams are encoded affects which "
		"container they can fit in.\n\nFor example, the MPEG-4 video container format (<bold>.mp4</> file) can \ncontain audio streams encoded with the "
		"<bold>mp4a</> codec, but doesn't\nsupport audio encoded with the <bold>opus</> codec (which yt-dlp considers\nto be the better "
		"of the two).\n\nFor that reason, if you select <bold>mp4</> "
		"as the preferred video container,\nyou must select <bold>m4a</> as the preferred audio container. Otherwise,\nyt-dlp will be forced to "
		"merge the streams into an <bold>.mkv</> file instead\nof an <bold>.mp4</> file (when combining an <bold>.mp4</> video-only format "
		"with\nan incompatible audio-only format).")},

		proxy_tip {l10n::tr("Tell yt-dlp to use a proxy server (this passes <bold>--proxy</> to yt-dlp)\n\n"
		"\tHTTP proxy:  <bold>IP_ADDRESS:PORT</>\n\n\tSOCKS proxy:  <bold>socks5://IP_ADDRESS:PORT</>\n\n"
		"\tSOCKS proxy with authentication:  <bold>socks5://USER:PASS@IP_ADDRESS:PORT</>\t")},

		codec_tip {l10n::tr("In the context of digital video and audio, a codec is a processing algorithm\nused to compress data, and the "
		"process of compressing data with a codec\nis called \"encoding\".\n\nA website like YouTube may offer multiple formats that "
		"use the same\ncontainer, but different codecs, so specifying a preferred codec can prevent\nunwanted formats from being downloaded.")},

		ffmpeg_tip {l10n::tr("Here you can tell the program where to put the FFmpeg files when\nit updates FFmpeg (via Settings->Updater). "
			"If the folder you choose\nis not the yt-dlp folder, the program will offer to set up yt-dlp\n(via config file) "
			"to look for the FFmpeg files in that folder.\n<bold>.\\ </>means the program folder (where the EwP Media Queue launcher is located).")},

		ytdlp_tip {l10n::tr("<bold>.\\ </>means the program folder (where the EwP Media Queue launcher is located).")},
		
		maxinfo_tip {l10n::tr("When a URL is added to the queue, the program uses yt-dlp to get info about it,\nand about the media that can be "
			"downloaded from it. When adding multiple\nURLs to the queue (either by pasting a list of URLs or by splitting a playlist), "
			"the\nprogram uses multiple concurrent yt-dlp instances, up to a maximum of 4 by\ndefault. You can increase this number "
			"up to the number of logical processors on\nyour system, but you should be aware of a few considerations before you do.\n\n"
			"First, if you're downloading a lot from YouTube, you should consider the\npossibility that you might get banned "
			"for making too many requests too quickly.\nI don't know how likely that is to happen, but I know it's possible.\n\n"
			"Second, yt-dlp eats a lot of CPU resources for what it does, because Python is an\ninterpreted language (yt-dlp.exe "
			"contains the Python interpreter, which runs the\nyt-dlp program). It's possible to max out your CPU utilization by "
			"increasing this\nnumber, and the responsiveness of the interface may be lowered.")},
		
		cookie_options_tip {l10n::tr("Additional options for the <bold>--cookies-from-browser</> argument,\nin the format <bold>[:PROFILE][::CONTAINER]</>."
			"\n\nThe text you type is passed to yt-dlp as is, without any validation.")},

		cookies_tip {l10n::tr("The program will use <bold>--cookies-from-browser</> when downloading\nand when getting data for a URL.\n\nThis will cause "
			"yt-dlp to automatically authenticate with the website\nyou're downloading from, if you're logged into it in your browser.\n\n"
			"Use the drop-down list to select which browser to get cookies from,\nand type any additional options in the textbox.\n\n"
			"WARNING: Due to recent changes to how Chrome handles cookies,\nthis will probably not work with Chrome.")};

	l_cookie_options.tooltip(cookie_options_tip);
	tb_cookies.tooltip(cookie_options_tip);
	l_cookies.tooltip(cookies_tip);
	com_cookies.tooltip(cookies_tip);

	l_ffmpeg.tooltip(ffmpeg_tip);
	l_ffmpeg_path.tooltip(ffmpeg_tip);
	l_ytdlp.tooltip(ytdlp_tip);
	l_ytdlp_path.tooltip(ytdlp_tip);

	cb_proxy.tooltip(proxy_tip);
	tb_proxy.tooltip(proxy_tip);

	auto premium_handler = [&]
	{
		auto &plc {ytdlp.get_place()};
		if(resolution_index(com_res.option()) > 4 || com_vcodec.option() == 0 || com_vcodec.option() == 3)
		{
			plc.field_display("row_premium", false);
			plc.field_display("spacer_premium", false);
		}
		else
		{
			plc.field_display("row_premium", true);
			plc.field_display("spacer_premium", true);
		}
		plc.collocate();
		nana::api::refresh_window(ytdlp);
	};

	for(auto &opt : com_vcodec_options)
		com_vcodec.push_back((opt == L"none" && l10n::polish) ? "brak" : nana::to_utf8(opt));
	com_vcodec.events().selected(premium_handler);

	for(auto &opt : com_acodec_options)
		com_acodec.push_back((opt == L"none" && l10n::polish) ? "brak" : nana::to_utf8(opt));

	for(auto &opt : com_video_options)
		com_video.push_back((opt == L"none" && l10n::polish) ? "brak" : nana::to_utf8(opt));

	for(auto &opt : com_audio_options)
		com_audio.push_back((opt == L"none" && l10n::polish) ? "brak" : nana::to_utf8(opt));

	for(unsigned i = 0; i < com_res_options.size(); ++i)
		com_res.push_back(l10n::polish && resolution_index(i) == 0 ? "brak" : nana::to_utf8(com_res_options[resolution_index(i)]));

	for(auto &opt : com_cookies_options)
		com_cookies.push_back((opt == L"none" && l10n::polish) ? "brak" : nana::to_utf8(opt));

	com_res.events().selected(premium_handler);
	com_res.tooltip(res_tip);
	l_res.tooltip(res_tip);
	l_maxdl.tooltip(maxdl_tip);
	sb_maxdl.tooltip(maxdl_tip);
	l_maxinfo.tooltip(maxinfo_tip);
	sb_maxinfo.tooltip(maxinfo_tip);
	l_template.tooltip(template_tip);
	tb_template.tooltip(template_tip);
	l_playlist.tooltip(playlist_tip);
	tb_playlist.tooltip(playlist_tip);
	l_video.tooltip(container_tip);
	l_audio.tooltip(container_tip);
	com_video.tooltip(container_tip);
	com_audio.tooltip(container_tip);
	l_vcodec.tooltip(codec_tip);
	com_vcodec.tooltip(codec_tip);
	l_acodec.tooltip(codec_tip);
	com_acodec.tooltip(codec_tip);

	fm.events().unload([&](const nana::arg_unload &arg)
	{
		if(engine_install.valid())
		{
			arg.cancel = true;
			prog_updater_misc.caption(l10n::tr("Cancel the update or wait for it to finish."));
			return;
		}
		engine_page = false;
		start_page = tree.selected_page();
		update_conf();

		updater_working = false;
		if(thr_updater.joinable())
			thr_updater.join();
		if(thr_updater_deno.joinable())
			thr_updater_deno.join();
		if(thr_releases_ffmpeg.joinable())
			thr_releases_ffmpeg.detach();
		if(thr_versions.joinable())
			thr_versions.detach();
		if(thr_ver_ffmpeg.joinable())
			thr_ver_ffmpeg.detach();

		conf.unfinished_queue_items.clear();
		lbq.auto_draw(false);
		for(size_t cat {0}; cat < lbq.size_categ(); cat++)
		{
			auto icat {lbq.at(cat)};
			if(icat.size())
			{
				auto &qitems {conf.unfinished_queue_items.emplace_back(icat.text(), std::vector<std::string>{}).second};
				for(auto item : icat)
				{
					const auto &bottom {bottoms.at(item.value<lbqval_t>().url)};
					const auto outfile {bottom.outfile.filename().string()};
					if(conf.cb_display_custom_filenames)
					{
						if(!bottom.outfile.empty())
							item.text(2, outfile);
					}
					else
					{
						if(item.text(2).size() == outfile.size())
						{
							std::string media_title {bottom.media_title};
							if(!nana::is_utf8(media_title))
							{
								std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t> u16conv;
								auto u16str {u16conv.from_bytes(media_title)};
								std::wstring wstr(u16str.size(), L'\0');
								memcpy(&wstr.front(), &u16str.front(), wstr.size() * 2);
								std::wstring_convert<std::codecvt_utf8<wchar_t>> u8conv;
								media_title = u8conv.to_bytes(wstr);
							}
							item.text(2, media_title);
						}
					}

					const auto text {item.text(3)};
					if(text != "done" || bottom.keep_completed)
						qitems.push_back(nana::to_utf8(item.value<lbqval_t>().url));
				}
			}
		}
		lbq.auto_draw(true);

		if(!fn_write_conf() && errno)
		{
			std::string error {std::strerror(errno)};
			widgets::msgbox mbox {fm, l10n::tr("EwP Media Queue - error writing settings file")};
			mbox.icon(MB_ICONERROR);
			(mbox << confpath.string() << l10n::tr("\n\nAn error occured when trying to save the settings file:\n\n") << error)();
		}
	});

	tree.page_callback([&](std::string name)
	{
		if(name == "updater")
		{
			session_github_token = tb_token.caption();
			if(!engine_page)
			{
				updater_check_paths(false);
				updater_init_page(fm);
			}
			else updater_display_version_ytdlp();
			nana::api::refresh_window(updater);
		}
		else if(name == "presets")
		{
			if(update_conf) update_conf();
			const auto w_presets {presets.size().width};
			change_field_attr(presets.get_place(), "l_pinfo", "weight", l_pinfo.measure(w_presets - 12).height);
			presets.collocate();
		}
		else if(name == "gui")
		{
			const auto w_gui {gui.size().width};
			change_field_attr(gui.get_place(), "l_token_info", "weight", l_token_info.measure(w_gui).height, true);
			gui.get_place().field_display("cb_custom_dark_theme", theme::is_dark());
			gui.get_place().field_display("cb_custom_light_theme", !theme::is_dark());
			gui.collocate();
			nana::api::refresh_window(gui);
		}
	});
	

	fm.theme_callback([&](bool dark)
	{
		apply_theme(dark);
		fm.bgcolor(theme::fmbg);
		l_sblock.caption(std::regex_replace(sblock_text, std::regex {"\\b(0x)"}, theme::is_dark() ? link_dark : link_light));
		l_token_info.caption(std::regex_replace(token_info_text, std::regex {"\\b(0x)"}, theme::is_dark() ? link_dark : link_light));
		l_about_ver.caption(std::regex_replace(vertext, std::regex {"\\b(0x)"}, theme::is_dark() ? link_dark : link_light));
		updater_display_version_deno();
		updater_display_version_ytdlp();
		updater_display_version_ffmpeg();
		gui.get_place().field_display("cb_custom_dark_theme", dark);
		gui.get_place().field_display("cb_custom_light_theme", !dark);
		gui.get_place().collocate();
		return true;
	});

	if(conf.cbtheme == 2)
		fm.system_theme(true);
	else fm.dark_theme(conf.cbtheme == 0);

	update_preset_widgets();
	tree.select(open_updater ? "updater" : start_page);
	fm.collocate();
	fm.modality();
}


void GUI::fm_settings_info(nana::window owner, nana::window page, unsigned height)
{
	using namespace nana;
	using ::widgets::theme;
	// Copy only the preference rows at 1:1. Never include proxy or cookie fields.
	paint::graphics snapshot;
	{
		paint::graphics view;
		// Lightweight labels and checkboxes live on the composited root surface.
		point origin {};
		const auto width = API::get_widget(page)->size().width;
		if(API::root_graphics(owner, view) && API::calc_screen_point(page, origin) &&
			API::calc_window_point(owner, origin) && origin.x >= 0 && origin.y >= 0 &&
			width && height && origin.x + width <= view.width() && origin.y + height <= view.height())
		{
			snapshot.make({width, height});
			snapshot.bitblt(rectangle {snapshot.size()}, view, origin);
		}
	}
	themed_form fm {nullptr, owner, {}, appear::decorate{}};
	fm.caption(title + l10n::tr(" - Format preferences"));
	fm.snap(conf.cbsnap);
	const int gap = fm.dpi_scale(22);
	const int width = (std::max)(fm.dpi_scale(600), int(snapshot.width()));
	fm.center(width + 2 * gap, snapshot.height() + fm.dpi_scale(356), false);
	fm.div("vert <><weight=34 <><close weight=120><>><weight=20>");
	::widgets::Button close {fm, l10n::tr("Close")};
	fm["close"] << close;
	close.events().click([&] { fm.close(); });
	fm.events().key_press([&](const arg_keyboard &arg) { if(arg.key == keyboard::escape) fm.close(); });

	drawing {fm}.draw([&](paint::graphics &g)
	{
		int y = gap;
		g.typeface(paint::font_info {::widgets::queue_font, 13, {600}});
		g.string({gap,y}, l10n::tr("How yt-dlp chooses a format"), theme::title_fg);
		y += fm.dpi_scale(38);
		if(!snapshot.empty())
		{
			snapshot.paste(g, gap, y);
			y += int(snapshot.height()) + gap;
		}
		g.typeface(paint::font_info {::widgets::queue_font, 10, {500}});
		const int leading = int(g.text_extent_size("Ag").height) + fm.dpi_scale(5);
		auto paragraph = [&](const char *text)
		{
			std::vector<std::pair<std::string,int>> line;
			int used = 0;
			auto flush = [&](bool last)
			{
				int x = gap;
				const int n = int(line.size()) - 1;
				for(int i = 0; i <= n; ++i)
				{
					g.string({x,y}, line[i].first, theme::Label_fg);
					x += line[i].second;
					if(i < n) x += last ? fm.dpi_scale(4) : (width-used)*(i+1)/n - (width-used)*i/n;
				}
				y += leading;
				line.clear();
				used = 0;
			};
			std::istringstream input {text};
			for(std::string word; input >> word; )
			{
				int size = int(g.text_extent_size(word).width);
				if(!line.empty() && used + int(line.size()) * fm.dpi_scale(4) + size > width) flush(false);
				line.emplace_back(word,size);
				used += size;
			}
			flush(true);
			y += fm.dpi_scale(10);
		};
		paragraph(l10n::tr("The settings above guide automatic selection. Leave a preference at none to use the usual yt-dlp ranking for that property."));
		paragraph(l10n::tr("Best available favors the highest resolution. A 2160p limit still allows a 1080p source. Container, codec and frame rate preferences help rank the available streams."));
		paragraph(l10n::tr("To set the saved file type, use Video container in Select formats. Advanced streams and a custom -f argument can override automatic stream selection."));
	});
	fm.theme_callback([&](bool) { fm.bgcolor(theme::fmbg); fm.refresh_widgets(); return false; });
	fm.dark_theme(theme::is_dark());
	fm.collocate();
	fm.modality();
}


void GUI::make_updater_page(themed_form &parent)
{
	updater.div(R"(vert
		<weight=16> <sep1 weight=3> <weight=14>
		<weight=30 <l_ver weight=115> <weight=10> <l_vertext> <cb_check_engine weight=240>> <weight=20>
		<sep2 weight=3> <weight=20>
		<weight=25 <l_ytdlp weight=132> <weight=10> <l_ytdlp_path> <weight=10> <btn_copy_engine weight=105>> <weight=20>
		<weight=25 <l_ffmpeg weight=132> <weight=10> <l_ffmpeg_path> > <weight=20>
		<weight=30 <l_ver_ytdlp weight=170> <weight=10> <l_ytdlp_text> > <weight=11>
		<weight=30 <l_ver_ffmpeg weight=170> <weight=10> <l_ffmpeg_text> > <weight=13>
		<channel weight=25 <l_channel weight=170> <weight=20> <cb_chan_stable weight=112> <weight=10> <cb_chan_nightly weight=110> <> >
		<channel_spacer weight=17> <weight=25 <weight=14> <cb_ffplay>> <weight=20>
		<weight=30 <prog_misc>> <weight=25>
		<weight=30 <> <btn_check_engine weight=145> <weight=12> <btn_update_ytdlp weight=160> <weight=12> <btn_update_ffmpeg weight=160> <> >
		<deno_section vert weight=121
			<weight=25> <sep3 weight=3> <weight=20>
			<weight=30 <l_ver_deno weight=150> <weight=10> <l_deno_text> > <weight=13>
			<weight=30 <btn_update_deno weight=140> <weight=20> <prog_deno>>
		>
	)");

	if(win7)
	{
		updater.get_place().field_display("channel", false);
		updater.get_place().field_display("channel_spacer", false);
	}

	if(win7 || !X64)
		updater.get_place().field_display("deno_section", false);

	l_ytdlp.create(updater, l10n::tr("Path to yt-dlp:"));
	l_ffmpeg.create(updater, l10n::tr("FFmpeg folder:"));
	l_ytdlp_path.create(updater, &engine_status.target);
	btn_copy_engine.create(updater, l10n::tr("Copy path"));
	btn_copy_engine.events().click([this] { util::set_clipboard_text(hwnd, engine_path().wstring()); });
	l_ffmpeg_path.create(updater, &conf.ffmpeg_path);
	l_ver.create(updater, l10n::tr("GUI version:"));
	l_ver_ytdlp.create(updater, l10n::tr("yt-dlp versions:"));
	l_ver_ffmpeg.create(updater, l10n::tr("Latest FFmpeg version:"));
	l_ver_deno.create(updater, l10n::tr("Latest Deno version:"));
	l_channel.create(updater, l10n::tr("yt-dlp release channel:"));
	l_vertext.create(updater, ver_tag + l10n::tr(" (manual)"));
	l_ytdlp_text.create(updater, l10n::tr("checking..."));
	l_ffmpeg_text.create(updater, l10n::tr("checking..."));
	l_deno_text.create(updater, l10n::tr("checking..."));
	btn_check_engine.create(updater, l10n::tr("Check yt-dlp"));
	cb_check_engine.create(updater, l10n::tr("Check yt-dlp at startup"));
	cb_check_engine.check(conf.check_yt_dlp_on_startup);
	cb_check_engine.events().checked([this] { conf.check_yt_dlp_on_startup = cb_check_engine.checked(); });
	cb_check_engine.tooltip(l10n::tr("Check GitHub for a new version on launch. Installation always requires a click."));
	btn_update_ytdlp.create(updater, l10n::tr("Update yt-dlp"));
	btn_update_ffmpeg.create(updater, l10n::tr("Update FFmpeg"));
	btn_update_deno.create(updater, l10n::tr("Update Deno"));
	cb_chan_stable.create(updater, l10n::tr("Stable"));
	cb_chan_nightly.create(updater, l10n::tr("Nightly"));
	cb_ffplay.create(updater, l10n::tr("When updating ffmpeg, also extract \"ffplay.exe\""));
	prog_updater_misc.create(updater);
	prog_updater_deno.create(updater);
	sep1.create(updater, "EwP Media Queue");
	sep2.create(updater, "ffmpeg & yt-dlp");
	sep3.create(updater, l10n::tr("JavaScript runtime"));

	updater["sep1"] << sep1;
	updater["l_ver"] << l_ver;
	updater["l_vertext"] << l_vertext;
	updater["sep2"] << sep2;
	updater["l_channel"] << l_channel;
	updater["cb_chan_stable"] << cb_chan_stable;
	updater["cb_chan_nightly"] << cb_chan_nightly;
	updater["cb_ffplay"] << cb_ffplay;
	updater["l_ver_ytdlp"] << l_ver_ytdlp;
	updater["l_ver_ffmpeg"] << l_ver_ffmpeg;
	updater["l_ytdlp_text"] << l_ytdlp_text;
	updater["l_ffmpeg_text"] << l_ffmpeg_text;
	updater["btn_check_engine"] << btn_check_engine;
	updater["cb_check_engine"] << cb_check_engine;
	updater["btn_update_ytdlp"] << btn_update_ytdlp;
	updater["btn_update_ffmpeg"] << btn_update_ffmpeg;
	updater["prog_misc"] << prog_updater_misc;
	updater["l_ytdlp"] << l_ytdlp;
	updater["l_ytdlp_path"] << l_ytdlp_path;
	updater["btn_copy_engine"] << btn_copy_engine;
	updater["l_ffmpeg"] << l_ffmpeg;
	updater["l_ffmpeg_path"] << l_ffmpeg_path;
	updater["sep3"] << sep3;
	updater["l_ver_deno"] << l_ver_deno;
	updater["l_deno_text"] << l_deno_text;
	updater["btn_update_deno"] << btn_update_deno;
	updater["prog_deno"] << prog_updater_deno;

	cb_ffplay.check(conf.cb_ffplay);
	cb_chan_stable.radio(true);
	cb_chan_nightly.radio(true);

	cb_chan_stable.tooltip(l10n::tr("Official stable releases. Switching channels never installs an older version."));
	cb_chan_nightly.tooltip(l10n::tr("More frequent builds, including recent site fixes."));
	if(!rgp_chan.size())
	{
		rgp_chan.add(cb_chan_stable);
		rgp_chan.add(cb_chan_nightly);
	}

	btn_update_ytdlp.enabled(false);
	btn_update_ffmpeg.enabled(false);
	btn_update_deno.enabled(false);
	l_ver_ytdlp.text_align(nana::align::right, nana::align_v::center);
	l_ytdlp_text.format(false);
	l_ytdlp_text.events().click([this]
	{
		if(engine_status.latest)
			nana::system::open_url("https://github.com/" + engine::repo(engine_status.nightly) +
				"/releases/tag/" + engine_status.latest->tag);
	});
	l_ffmpeg_text.format(true);
	l_deno_text.format(true);

	l_ytdlp_path.events().click([&]
	{
		if(engine_in_use() || engine_check.valid() || engine_install.valid()) return;
		nana::filebox fb {updater, true};
		if(!conf.ytdlp_path.empty())
		{
			if(conf.ytdlp_path.string().find(".\\") == 0)
				fb.init_file(appdir / conf.ytdlp_path.filename());
			else fb.init_file(conf.ytdlp_path);
		}
		else fb.init_path(appdir);
		fb.allow_multi_select(false);
		fb.add_filter(l10n::tr("yt-dlp executable"), ytdlp_fname + (win7 ? "" : ";ytdl-patched-red.exe"));
		fb.title(l10n::tr("Locate and select ") + ytdlp_fname + (win7 ? "" : l10n::tr(" or ytdl-patched-red.exe")));
		auto res {fb()};
		if(res.size())
		{
			auto path {res.front()};
			auto fname {path.filename().string()};
			if(fname == ytdlp_fname || fname == "ytdl-patched-red.exe")
			{
				conf.ytdlp_path = util::to_relative_path(path);
				check_engine(true);
			}
		}
	});

	l_ffmpeg_path.events().click([&](const nana::arg_click &arg)
	{
		nana::folderbox fb {updater, conf.ffmpeg_path.empty() ? (conf.ytdlp_path.empty() ? appdir : conf.ytdlp_path.parent_path()) : conf.ffmpeg_path};
		fb.allow_multi_select(false);
		fb.title(l10n::tr("Locate and select the FFmpeg folder"));
		auto res {fb()};
		if(res.size())
		{
			const auto orig_path {conf.ffmpeg_path};
			conf.ffmpeg_path = util::to_relative_path(res.front());
			l_ffmpeg_path.update_caption();
			if(!updater_check_paths(true))
			{
				widgets::msgbox mbox {parent, l10n::tr("Custom FFmpeg folder"), nana::msgbox::yes_no};
				mbox << conf.ffmpeg_path.string() << l10n::tr("\n\nThe selected folder doesn't seem to contain ffmpeg.exe. "
					"Are you sure you want to use this folder for the FFmpeg files?\n\nPress \"Yes\" if you intend to "
					"add the FFmpeg files to the folder (you can use the updater to download the latest version).\n\n"
					"Press \"No\" to choose a different folder.");
				if(mbox() == IDNO)
				{
					conf.ffmpeg_path = orig_path;
					updater_check_paths(true);
					l_ffmpeg_path.events().click.emit(arg, arg.window_handle);
					return;
				}
			}

			get_version_ffmpeg();
			if(!updater_t1.started())
				updater_t1.start();
			if(!conf.ytdlp_path.empty())
			{
				auto ytdlp_dir {conf.ytdlp_path.parent_path()};
				if(ytdlp_dir.string() == ".")
					ytdlp_dir = ".\\";
				if(ytdlp_dir != conf.ffmpeg_path)
				{
					if(!fs::exists(ytdlp_dir / "yt-dlp.conf"))
					{
						widgets::msgbox mbox {parent, l10n::tr("Custom FFmpeg folder"), nana::msgbox::yes_no};
						mbox.icon(nana::msgbox::icon_question);
						std::string msg {l10n::tr("When updating FFmpeg, the program will put the FFmpeg files in the "
							"folder you selected. There's just one problem though, the folder you selected is not "
							"the same as the folder that contains yt-dlp.exe, so yt-dlp will not know how to find "
							"the FFmpeg files.\n\n[ Yes ] To fix that, a configuration file (yt-dlp.conf) containing the "
							"argument \"--ffmpeg-location\" can be created in the yt-dlp folder.\n\n[ No ] Or, the program "
							"can pass \"--ffmpeg-location\" to yt-dlp through the command line.\n\n"
							"Should the program create yt-dlp.conf for you now?")};
						if((mbox << msg)() == IDYES)
						{
							auto conf_path {ytdlp_dir / "yt-dlp.conf"};
							std::ofstream of {conf_path};
							if(of.good())
							{
								of << "--ffmpeg-location " << conf.ffmpeg_path;
								widgets::msgbox mb {parent, l10n::tr("Custom FFmpeg folder")};
								mb.icon(nana::msgbox::icon_information) << conf_path.string() <<
									l10n::tr("\n\nThe file has been created, and yt-dlp should now know where to find the FFmpeg files.");
								mb.show();
							}
							else
							{
								widgets::msgbox err {parent, l10n::tr("Custom FFmpeg folder")};
								err.icon(nana::msgbox::icon_error);
								err << conf_path.string() << l10n::tr("\n\nCould not open the file for writing! "
									"Make sure the yt-dlp folder isn't \"Program Files\" or any other "
									"folder that requires elevated priviliges for write access. Otherwise, "
									"you must use \"Run as administrator\" to launch EwP Media Queue.");
								err.show();
							}
						}
					}
					else
					{
						// if yt-dlp.conf doesn't contain --ffmpeg-location, warn user
						std::ifstream infile {ytdlp_dir / "yt-dlp.conf"};
						if(infile)
						{
							std::stringstream ss;
							ss << infile.rdbuf();
							infile.close();
							const auto &str {ss.str()};
							auto pos {str.find("--ffmpeg-location")};
							if(pos == -1)
							{
								widgets::msgbox mbox {parent, l10n::tr("Custom FFmpeg folder"), nana::msgbox::yes_no};
								mbox.icon(nana::msgbox::icon_question);
								std::string msg {l10n::tr("The yt-dlp folder contains a configuration file (yt-dlp.conf), "
									"but the file doesn't contain the argument \"--ffmpeg-location\". That argument "
									"must be present to tell yt-dlp where to find the FFmpeg files. "
									"Should the program add the argument to the config file?\n\n"
									"If you select \"no\", the program will have to pass \"--ffmpeg-location\" "
									"to yt-dlp through the command line.")};
								if((mbox << msg)() == IDYES)
								{
									std::ofstream ofs {ytdlp_dir / "yt-dlp.conf", std::ios_base::app};
									if(ofs.good())
									{
										ofs << "\n\n--ffmpeg-location " << conf.ffmpeg_path;
										nana::msgbox mb {parent, l10n::tr("Custom FFmpeg folder")};
										mb.icon(nana::msgbox::icon_information) << l10n::tr("The argument has been added.");
										mb.show();
									}
									else
									{
										widgets::msgbox err {parent, l10n::tr("Custom FFmpeg folder")};
										err.icon(nana::msgbox::icon_error);
										err << l10n::tr("Could not open file for writing! "
											"Make sure the yt-dlp folder isn't \"Program Files\" or any other "
											"folder that requires elevated priviliges for write access. Otherwise, "
											"you must use \"Run as administrator\" to launch EwP Media Queue.");
										err.show();
									}
								}
							}
							else // the config file contains --ffmpeg-location, attempt to update it
							{
								pos += 18;
								if(pos < str.size() - 1 && str[pos] == '\"')
								{
									auto pos2 {str.find('\"', pos + 1)};
									if(pos2 != -1)
									{
										auto path_from_config_file {str.substr(pos + 1, pos2 - pos - 1)};
										if(conf.ffmpeg_path != path_from_config_file)
										{
											std::ofstream ofs {ytdlp_dir / "yt-dlp.conf", std::ios_base::trunc};
											if(ofs.good())
											{
												ofs.write(str.data(), pos);
												ofs << conf.ffmpeg_path;
												if(pos2 + 1 < str.size())
													ofs << str.substr(pos2 + 1);
											}
										}
									}
								}
							}
						}
					}
				}
			}
		}
	});

	btn_update_ffmpeg.events().click([&parent, this]
	{
		if(engine_install.valid()) return;
		bool use_ytdlp_folder {!conf.ffmpeg_path.empty() && conf.ffmpeg_path == conf.ytdlp_path.parent_path()};
		if(conf.ffmpeg_path.empty())
		{
			if(util::is_dir_writable(appdir))
			{
				updater_update_ffmpeg(appdir);
				return;
			}
			else use_ytdlp_folder = true;
		}

		if(use_ytdlp_folder && !util::is_dir_writable(conf.ytdlp_path.parent_path()))
			use_ytdlp_folder = false;

		if(!use_ytdlp_folder && !conf.ffmpeg_path.empty())
		{
			if(!util::is_dir_writable(conf.ffmpeg_path))
			{
				if(util::is_dir_writable(appdir))
					updater_update_ffmpeg(appdir);
				else
				{
					::widgets::msgbox mbox {parent, l10n::tr("No place to put the ffmpeg files")};
					mbox.icon(nana::msgbox::icon_error);
					(mbox << l10n::tr("Neither the program folder, nor the specified yt-dlp folder can be written in. Run the program "
						"as administrator to fix that."))();
				}
				return;
			}
		}
		updater_update_ffmpeg(use_ytdlp_folder ? conf.ytdlp_path.parent_path() : conf.ffmpeg_path);
	});

	btn_check_engine.events().click([this] { check_engine(true); });
	btn_update_ytdlp.events().click([this] { install_engine(); });

	btn_update_deno.events().click([&parent, this]
	{
		if(engine_install.valid()) return;
		updater_update_deno(parent);
	});

	updater_t1.interval(std::chrono::milliseconds {300});
	updater_t1.elapse([this]
	{
		if(!thr_releases_ffmpeg.joinable())
		{
			updater_display_version_ffmpeg();
			updater_t1.stop();
		}
	});

	updater_t3.interval(std::chrono::milliseconds {300});
	updater_t3.elapse([this]
	{
		if(!thr_releases_deno.joinable())
		{
			if(!url_latest_deno_relnotes.empty())
			{
				nana::api::effects_edge_nimbus(l_deno_text, nana::effects::edge_nimbus::over);
				l_deno_text.tooltip(url_latest_deno_relnotes);
				l_deno_text.events().click.clear();
				l_deno_text.events().click([this]
				{
					nana::system::open_url(url_latest_deno_relnotes);
				});
			}
			updater_display_version_deno();
			btn_update_deno.enable(ver_deno_latest != ver_deno);
			if(!btn_update_deno.enabled())
				btn_update_deno.tooltip("");
			updater_t3.stop();
		}
	});

	rgp_chan.on_checked([this](const nana::arg_checkbox &arg)
	{
		if(!arg.widget->checked() || !engine_page || engine_install.valid()) return;
		const bool nightly = arg.widget->handle() == cb_chan_nightly;
		if(nightly != conf.ytdlp_nightly)
		{
			conf.ytdlp_nightly = nightly;
			check_engine(true);
		}
	});
}


void GUI::updater_display_version_ffmpeg()
{
	if(url_latest_ffmpeg.empty())
	{
		l_ffmpeg_text.error_mode(true);
		l_ffmpeg_text.caption(l10n::tr("unable to get from GitHub"));
		if(!inet_error.empty())
			l_ffmpeg_text.tooltip(inet_error);
	}
	else
	{
		l_ffmpeg_text.error_mode(false);
		if(ver_ffmpeg_latest > ver_ffmpeg)
		{
			std::string errclr {widgets::theme::is_dark() ? "<color=0xe09999>" : "<color=0xbb5555>"};
			l_ffmpeg_text.caption(ver_ffmpeg_latest.string() + l10n::tr("  (current = ") +
				(!fs::exists(conf.ffmpeg_path / "ffmpeg.exe") ? errclr + l10n::tr("not present</>)") : ver_ffmpeg.string() + ")"));
			btn_update_ffmpeg.enabled(true);
			btn_update_ffmpeg.tooltip(url_latest_ffmpeg);
		}
		else l_ffmpeg_text.caption(ver_ffmpeg_latest.string() + l10n::tr("  (current)"));
	}
};


fs::path GUI::engine_path() const
{
	return (appdir / (conf.ytdlp_path.empty() ? fs::path(ytdlp_fname) : conf.ytdlp_path)).lexically_normal();
}


bool GUI::engine_in_use()
{
	if(!queue_loaded || loading_cached_items || adding_links || removing_items ||
		total_info_threads || active_info_threads || updater_working || updater_working_deno)
		return true;
	for(const auto &[url, job] : bottoms)
		if(job->started || job->pending_start || job->info_thread.joinable() || job->dl_thread.joinable())
			return true;
	return false;
}


void GUI::check_engine(bool online)
{
	if(engine_install.valid() || engine_check.valid()) return;
	engine_message.clear();
	engine_status = {};
	engine_status.target = engine_path();
	engine_status.nightly = conf.ytdlp_nightly;
	// Checking is read-only. This task owns all its inputs and never touches a
	// window, so exiting during an offline check need not wait for the network.
	std::packaged_task<engine::status()> task {
		[path = engine_status.target, nightly = engine_status.nightly, online]
		{
			return engine::check(path, nightly, online);
		}};
	engine_check = task.get_future();
	std::thread(std::move(task)).detach();
	updater_display_version_ytdlp();
}


void GUI::install_engine()
{
	if(engine_install.valid())
	{
		engine_work.cancel = true;
		updater_display_version_ytdlp();
		return;
	}
	if(engine_check.valid() || engine_in_use() || !engine_status.available()) return;
	if(engine_path() != engine_status.target || engine_status.nightly != conf.ytdlp_nightly)
	{
		check_engine(true);
		return;
	}
	engine_message.clear();
	engine_work.cancel = false;
	engine_work.bytes = 0;
	engine_install = std::async(std::launch::async, engine::install, engine_status, std::ref(engine_work));
	prog_updater_misc.amount(engine_status.latest->bytes);
	prog_updater_misc.value(0);
	updater_display_version_ytdlp();
}


void GUI::poll_engine()
{
	using namespace std::chrono;
	if(g_exiting) return;
	bool changed = false;
	if(engine_check.valid() && engine_check.wait_for(seconds {0}) == std::future_status::ready)
	{
		try { engine_status = engine_check.get(); }
		catch(...) { engine_status.error = l10n::tr("Unable to check yt-dlp."); }
		if(engine_status.target != engine_path() || engine_status.nightly != conf.ytdlp_nightly)
		{
			check_engine(true);
			return;
		}
		if(auto v = engine::parse(engine_status.installed))
			manifest_sizes = *v > engine::version {2023, 11, 13, 0};
		changed = true;
	}
	if(engine_install.valid())
	{
		if(engine_install.wait_for(seconds {0}) != std::future_status::ready)
		{
			const auto bytes = engine_work.bytes.load();
			prog_updater_misc.value(bytes);
			if(!engine_work.cancel)
				prog_updater_misc.caption(bytes == engine_status.latest->bytes ? l10n::tr("Verifying SHA-256 and executable version...") :
					l10n::tr("Downloading yt-dlp  ") + std::to_string(100ull * bytes / engine_status.latest->bytes) + "%");
			return;
		}
		try { engine_message = engine_install.get(); }
		catch(...) { engine_message = l10n::tr("Update failed. Check the engine folder."); }
		prog_updater_misc.value(0);
		if(engine_message.empty())
		{
			conf.ytdlp_path = util::to_relative_path(engine_status.target);
			engine_status.installed = engine_status.latest->tag;
			engine_status.missing = false;
			engine_message = l10n::tr("yt-dlp updated to ") + engine_status.installed + ".";
			manifest_sizes = true;
			queue_save();
		}
		changed = true;
	}
	if(changed || (engine_page && engine_was_busy != engine_in_use()))
		updater_display_version_ytdlp();
}


void GUI::updater_display_version_ytdlp()
{
	bool checking = engine_check.valid(), installing = engine_install.valid();
	const auto &state = engine_status;
	const bool available = state.available();
	btn_settings.caption(available && !installing ? l10n::tr("Settings  *") : l10n::tr("Settings"));
	btn_settings.tooltip(available ? l10n::tr("Review yt-dlp ") + state.latest->tag + l10n::tr(" in Settings before installing.") :
		l10n::tr("Preferences (Ctrl+S), updates and desktop shortcut."));
	if(!engine_page) return;

	engine_was_busy = engine_in_use();
	const auto current = state.installed.empty() ? (state.missing ? "missing" : "unknown") : state.installed;
	std::string versions = l10n::tr("Installed ") + current;
	if(checking) versions = l10n::tr("Checking yt-dlp...");
	else if(state.latest)
	{
		versions = (state.missing ? std::string {l10n::tr("Not installed")} : current + l10n::tr(" installed")) + "   /   " + state.latest->tag + l10n::tr(" latest");
		if(current == state.latest->tag) versions = current + l10n::tr("   (up to date)");
		else if(!available) versions = current + l10n::tr(" installed   /   ") + state.latest->tag + l10n::tr(" older");
	}
	else if(state.error.empty()) versions += l10n::tr("   /   Not checked");
	l_ytdlp_text.caption(versions);
	l_ytdlp_text.tooltip(state.latest ? l10n::tr("Open release notes on GitHub.") : "");
	l_ytdlp_path.update_caption();
	l_ytdlp_path.tooltip(nana::to_utf8(engine_path().wstring()));

	const bool unlocked = !checking && !installing;
	l_ytdlp_path.enabled(unlocked && !engine_was_busy);
	btn_check_engine.enabled(unlocked);
	cb_chan_stable.enabled(unlocked);
	cb_chan_nightly.enabled(unlocked);
	btn_update_ytdlp.enabled(installing ? !engine_work.cancel : unlocked && available && !engine_was_busy);
	btn_update_ytdlp.caption(installing ? l10n::tr("Cancel update") : l10n::tr("Update yt-dlp"));
	if(!updater_working && !updater_working_deno)
	{
		std::string message = engine_message;
		if(installing) message = engine_work.cancel ? l10n::tr("Cancelling update...") : l10n::tr("Downloading yt-dlp...");
		else if(!state.error.empty()) message = state.error;
		else if(available && engine_was_busy) message = l10n::tr("Wait for inspections, downloads and other updates to finish.");
		else if(message.empty() && available) message = l10n::tr("New version available. Click Update yt-dlp to install.");
		prog_updater_misc.caption(message);
	}
}


void GUI::updater_display_version_deno()
{
	if(url_latest_deno.empty())
	{
		l_deno_text.error_mode(true);
		l_deno_text.caption(l10n::tr("unable to get from GitHub"));
		if(!inet_error.empty())
			l_deno_text.tooltip(inet_error);
	}
	else
	{
		bool not_present {false};
		if(conf.ytdlp_path.empty())
		{
			if(!fs::exists(appdir / "deno.exe"))
				not_present = true;
		}
		else if(!fs::exists(conf.ytdlp_path.parent_path() / "deno.exe"))
			not_present = true;
		l_deno_text.error_mode(false);
		std::string click_for_changelog {url_latest_deno_relnotes.empty() ? "" : l10n::tr("  [click for changelog]")};
		if(ver_deno_latest != ver_deno)
		{
			std::string errclr {widgets::theme::is_dark() ? "<color=0xe09999>" : "<color=0xbb5555>"};
			l_deno_text.caption(ver_deno_latest.string() + l10n::tr("  (current = ") +
				(not_present ? errclr + l10n::tr("not present</>)") + click_for_changelog : ver_deno.string() + ")" + click_for_changelog));
			btn_update_deno.enabled(true);
			btn_update_deno.tooltip(url_latest_deno);
		}
		else l_deno_text.caption(ver_deno_latest.string() + l10n::tr("  (current)") + click_for_changelog);
	}
}


void GUI::updater_update_deno(themed_form &parent)
{
	if(btn_update_deno.caption() != l10n::tr("Cancel"))
	{
		btn_update_deno.caption(l10n::tr("Cancel"));
		updater_working_deno = true;
		thr_updater_deno = std::thread {[this]
		{
			auto arc_path {fs::temp_directory_path() / url_latest_deno.substr(url_latest_deno.rfind('/') + 1)};
			unsigned progval {0};
			prog_updater_deno.amount(size_latest_deno);
			prog_updater_deno.value(0);
			auto cb_progress = [&](unsigned prog_chunk)
			{
				progval += prog_chunk;
				auto total {util::int_to_filesize(size_latest_deno, false)},
					pct {std::to_string(progval / (size_latest_deno / 100)) + '%'};
				prog_updater_deno.caption(arc_path.filename().string() + "  :  " + pct + (l10n::polish ? " z " : " of ") + total);
				prog_updater_deno.value(progval);
			};

			auto download_result {util::dl_inet_res(url_latest_deno, arc_path, &updater_working_deno, cb_progress)};

			if(updater_working_deno)
			{
				if(download_result.empty())
				{
					const fs::path tempdir {fs::temp_directory_path()};
					std::error_code ec;
					prog_updater_deno.caption(l10n::tr("Unpacking archive to temporary folder..."));
					if(fs::exists(tempdir / "deno.exe"))
						fs::remove(tempdir / "deno.exe", ec);
					auto error {util::extract_7z(arc_path, tempdir)};
					if(error.empty())
					{
						prog_updater_deno.caption(l10n::tr("Copying deno.exe to yt-dlp folder..."));
						fs::path denopath;
						if(conf.ytdlp_path.empty())
							denopath = appdir / "deno.exe";
						else denopath = conf.ytdlp_path.parent_path() / "deno.exe";
						if(fs::exists(denopath))
							fs::remove(denopath);
						//fs::rename(tempdir / "deno.exe", denopath, ec);
						fs::copy_file(tempdir / "deno.exe", denopath, ec);
						if(!ec)
						{
							ver_deno = ver_deno_latest;
							prog_updater_deno.caption(l10n::tr("Deno update complete"));
							l_deno_text.caption(ver_deno_latest.string() + l10n::tr("  (current)  [click to see changelog]"));
							l_deno_text.error_mode(false);
							btn_update_deno.tooltip("");
							btn_update_deno.enabled(false);
						}
						else prog_updater_deno.caption(l10n::tr("File copy error: ") + ec.message());
						fs::remove(tempdir / "deno.exe", ec);
					}
					else prog_updater_deno.caption(error);
					fs::remove(arc_path, ec);
				}
				else prog_updater_deno.caption(download_result);
				updater_working_deno = false;
				btn_update_deno.caption(l10n::tr("Update deno"));
				thr_updater_deno.detach();
			}
		}};
	}
}


void GUI::updater_update_ffmpeg(fs::path target)
{
	static fs::path arc_path;
	arc_path = fs::temp_directory_path() / url_latest_ffmpeg.substr(url_latest_ffmpeg.rfind('/') + 1);

	auto &btn = btn_update_ffmpeg;
	if(btn.caption() != l10n::tr("Cancel"))
	{
		btn.caption(l10n::tr("Cancel"));
		updater_working = true;
		thr_updater = std::thread {[target, this]
		{
			unsigned progval {0};
			const auto arc_size {size_latest_ffmpeg};
			const auto arc_url {url_latest_ffmpeg};
			prog_updater_misc.amount(arc_size);
			prog_updater_misc.value(0);
			auto cb_progress = [&](unsigned prog_chunk)
			{
				progval += prog_chunk;
				auto total {util::int_to_filesize(arc_size, false)},
					pct {std::to_string(progval / (arc_size / 100)) + '%'};
				prog_updater_misc.caption(arc_path.filename().string() + "  :  " + pct + (l10n::polish ? " z " : " of ") + total);
				prog_updater_misc.value(progval);
			};
			const auto download_result = util::dl_inet_res(arc_url, arc_path, &updater_working, cb_progress);
			if(updater_working)
			{
				if(download_result.empty())
				{
					fs::path tempdir {fs::temp_directory_path() / std::tmpnam(nullptr)};
					std::error_code ec;
					fs::create_directory(tempdir, ec);
					if(fs::exists(tempdir))
					{
						prog_updater_misc.caption(l10n::tr("Extracting files to temporary folder..."));
						auto error {util::extract_7z(arc_path, tempdir, cb_ffplay.checked() + 1)};
						if(error.empty())
						{
							prog_updater_misc.caption(std::string {l10n::tr("Copying files to ")} + (target == appdir ?
																				   l10n::tr("program folder...") : l10n::tr("FFmpeg folder...")));
							for(auto const &dir_entry : fs::recursive_directory_iterator {tempdir})
							{
								if(dir_entry.is_regular_file())
								{
									auto target_path {target / dir_entry.path().filename()};
									if(fs::exists(target_path))
										fs::remove(target_path, ec); // remove existing, otherwise copy operation fails
									fs::copy_file(dir_entry, target_path, ec);
									if(ec)
									{
										prog_updater_misc.caption(l10n::tr("Copy error: ") + ec.message());
										break;
									}
								}
							}
							if(!ec)
							{
								conf.ffmpeg_path = target;
								ver_ffmpeg = ver_ffmpeg_latest;
								btn_update_ffmpeg.enabled(false);
								prog_updater_misc.caption(l10n::tr("FFmpeg update complete"));
								l_ffmpeg_text.caption(ver_ffmpeg_latest.string() + l10n::tr("  (current)"));
								btn_update_ffmpeg.tooltip("");
								updater_check_paths(true);
							}
						}
						else prog_updater_misc.caption(l10n::tr("Error: ") + error);
					}
					else prog_updater_misc.caption(l10n::tr("!!! FAILED TO CREATE TEMPORARY DIRECTORY !!!"));

					fs::remove(arc_path, ec);
					fs::remove_all(tempdir, ec);
				}
				else prog_updater_misc.caption(download_result);

				btn_update_ffmpeg.caption(l10n::tr("Update FFmpeg"));
				updater_working = false;
				thr_updater.detach();
			}
		}};
	}
	else
	{
		updater_working = false;
		btn_update_ffmpeg.caption(l10n::tr("Update FFmpeg"));
		thr_updater.detach();
	}
};


void GUI::updater_init_page(nana::window parent_for_msgbox)
{
	l_ffmpeg_text.error_mode(false);
	l_ffmpeg_text.caption(l10n::tr("checking..."));
	l_deno_text.error_mode(false);
	l_deno_text.caption(l10n::tr("checking..."));

	if(prog_updater_misc.value() == prog_updater_misc.amount())
	{
		prog_updater_misc.value(0);
		prog_updater_misc.caption("");
	}

	if(prog_updater_deno.value() == prog_updater_deno.amount())
	{
		prog_updater_deno.value(0);
		prog_updater_deno.caption("");
	}

	if(url_latest_ffmpeg.empty())
	{
		get_latest_ffmpeg(parent_for_msgbox);
		updater_t1.start();
	}
	else updater_display_version_ffmpeg();

	if(X64 && !win7)
	{
		if(url_latest_deno.empty())
		{
			get_latest_deno(parent_for_msgbox);
			updater_t3.start();
		}
		else updater_display_version_deno();

		if(!url_latest_deno_relnotes.empty())
		{
			nana::api::effects_edge_nimbus(l_deno_text, nana::effects::edge_nimbus::over);
			l_deno_text.tooltip(url_latest_deno_relnotes);
			l_deno_text.events().click.clear();
			l_deno_text.events().click([this]
			{
				nana::system::open_url(url_latest_deno_relnotes);
			});
		}
	}

	if(conf.ytdlp_nightly)
		cb_chan_nightly.check(true);
	else cb_chan_stable.check(true);
	engine_page = true;
	updater_display_version_ytdlp();
}


bool GUI::updater_check_paths(bool ffmpeg_only)
{
	if(!fs::exists(conf.ffmpeg_path / "ffmpeg.exe"))
	{
		if(conf.ffmpeg_path == fs::current_path() || conf.ffmpeg_path.empty() && !fs::exists(appdir / "ffmpeg.exe"))
			l_ffmpeg_path.caption(l10n::tr("!!!  FFMPEG.EXE NOT FOUND IN THE PROGRAM FOLDER  !!!"));
		else l_ffmpeg_path.caption(l10n::tr("!!!  FFMPEG.EXE NOT FOUND IN THE SELECTED FOLDER  !!!"));
		ver_ffmpeg = {0, 0, 0};
		l_ffmpeg_path.refresh_theme();
		updater_t1.start();
		if(ffmpeg_only) return false;
	}
	else
	{
		if(conf.ffmpeg_path == appdir / "ffmpeg.exe" && fs::exists(appdir / "ffmpeg.exe"))
			conf.ffmpeg_path = ".\\";
		l_ffmpeg_path.update_caption();
		l_ffmpeg_path.refresh_theme();
	}

	if(!ffmpeg_only)
	{
		l_ytdlp_path.update_caption();
		l_ytdlp_path.refresh_theme();
	}
	return true;
}