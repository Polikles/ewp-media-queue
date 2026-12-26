#include "../gui.hpp"
#include "../subtitle_list.hpp"


void GUI::fm_subs()
{
	using namespace nana;
	using ::widgets::theme;
	auto url {qurl};
	auto &bottom {bottoms.at(url)};
	if(!bottom.queue_info_ready || bottom.started || bottom.pending_start) return;
	auto &vidinfo {bottom.is_scplaylist ? bottom.playlist_info["entries"][0] : bottom.vidinfo};

	themed_form fm {nullptr, *this, {}, appear::decorate<appear::minimize, appear::sizable>{}};
	fm.center(550, 525);
	fm.caption(title + l10n::tr(" - subtitle selection"));
	fm.bgcolor(theme::fmbg);
	fm.snap(conf.cbsnap);
	fm.div(R"(
		vert margin=20
		<help_row weight=22 <pic_help weight=22> <weight=3> <l_help>> <help_spacer weight=10>
		<msg_row weight=30 <l_message>> <msg_spacer weight=15>
		<lb_lang>
		<spacer1 weight=20>
		<fmt_row weight=25 <l_sub_format weight=110> <weight=10> <com_subs weight=84> <>> <spacer4 weight=15>
		<cb_row weight=26 <cb_sub_selection>> <spacer2 weight=20>
		<info_row weight=25 <l_info weight=100px> <weight=10> <btn_clear weight=25>> <spacer3 weight=20>
		<btn_row weight=35 <> <btn_ok weight=110> <> <btn_cancel weight=110> <>>
	)");

	::widgets::Combox com_subs {fm};
	::widgets::Title l_message {fm, l10n::tr("No matching tracks. Check the language filter.")};
	::widgets::Label l_sub_format {fm, l10n::tr("Subtitle format:")};
	::widgets::Text l_info {fm}, l_help {fm, l10n::tr("No tracks checked = match each item's audio language.")};
	::widgets::cbox cb_sub_selection {fm, l10n::tr("Make this selection the default for all downloads")};
	::widgets::Button btn_ok {fm, "OK"}, btn_cancel {fm, l10n::tr("Cancel")}, btn_clear {fm};
	nana::picture pic_help {fm};

	nana::paint::image img_help;	
	const auto dpi {nana::api::screen_dpi(true)};
	if(dpi >= 240)
		img_help.open(arr_info48a_png, sizeof arr_info48a_png);
	else if(dpi >= 144)
		img_help.open(arr_info32_png, sizeof arr_info32_png);
	else if(dpi > 96)
		img_help.open(arr_info22_ico, sizeof arr_info22_ico);
	else img_help.open(arr_info16_ico, sizeof arr_info16_ico);
	pic_help.load(img_help);
	pic_help.transparent(true);
	pic_help.align(align::center, align_v::center);

	if(!conf.subtitle_filter.empty()) l_help.caption(l10n::tr("Other languages: ") + conf.subtitle_filter + l10n::tr(". Uncheck all to match audio."));
	l_help.format(false);
	l_help.typeface(nana::paint::font_info {"Segoe UI", 10});

	::widgets::Listbox lb_lang {fm};
	lb_lang.sortable(false);
	lb_lang.checkable(true);
	lb_lang.enable_single(true, false);
	lb_lang.typeface(paint::font_info {::widgets::queue_font, 10});
	lb_lang.scheme().item_height_ex = 8;
	lb_lang.append_header("", 100);
	lb_lang.column_movable(false);
	lb_lang.column_resizable(false);
	lb_lang.show_header(false);

	btn_ok.tooltip(l10n::tr("Select tracks to override automatic matching. Leave all unchecked to follow each item's audio."));
	btn_clear.tooltip(l10n::tr("Stop using this for all downloads by default"));
	btn_clear.events().click([&]
	{
		conf.sub_langs.clear();
		conf.sub_format.clear();
		fm.get_place().field_display("info_row", false);
		fm.get_place().field_display("spacer3", false);
		fm.change_field_attr("spacer2", "weight", 20);
		if(!lb_lang.item_count())
			fm.get_place().field_display("spacer4", false);
		fm.collocate();
	});

	if(dpi >= 240)
	{
		btn_clear.image(arr_erase48_png, sizeof arr_erase48_png);
		btn_clear.image_disabled(arr_erase48_disabled_png, sizeof arr_erase48_disabled_png);
	}
	else if(dpi >= 192)
	{
		btn_clear.image(arr_erase32_png, sizeof arr_erase32_png);
		btn_clear.image_disabled(arr_erase32_disabled_png, sizeof arr_erase32_disabled_png);
	}
	else if(dpi > 96)
	{
		btn_clear.image(arr_erase22_ico, sizeof arr_erase22_ico);
		btn_clear.image_disabled(arr_erase22_disabled_ico, sizeof arr_erase22_disabled_ico);
	}
	else
	{
		btn_clear.image(arr_erase16_ico, sizeof arr_erase16_ico);
		btn_clear.image_disabled(arr_erase16_disabled_ico, sizeof arr_erase16_disabled_ico);
	}

	fm["pic_help"] << pic_help;
	fm["l_help"] << l_help;
	fm["lb_lang"] << lb_lang;
	fm["l_message"] << l_message;
	fm["l_sub_format"] << l_sub_format;
	fm["com_subs"] << com_subs;
	fm["cb_sub_selection"] << cb_sub_selection;
	fm["l_info"] << l_info;
	fm["btn_ok"] << btn_ok;
	fm["btn_cancel"] << btn_cancel;
	fm["btn_clear"] << btn_clear;

	if(conf.sub_langs.empty() && conf.sub_format.empty())
	{
		fm.get_place().field_display("info_row", false);
		fm.get_place().field_display("spacer3", false);
	}
	else
	{
		fm.change_field_attr("spacer2", "weight", 10);
		std::string strfmt {conf.sub_format.empty() ? "" : conf.sub_format};
		l_info.caption(l10n::tr("Current default: ") + strfmt + (conf.sub_langs.empty() ? "" : (strfmt.empty() ? conf.sub_langs : " | " + conf.sub_langs)));
		fm.change_field_attr("l_info", "weight", l_info.measure(0).width);
	}

	std::vector<std::string> lang_codes;
	if(!bottom.match_audio_language())
	{
		std::stringstream ss {bottom.subtitle_languages()};
		std::string lang_code;
		while(std::getline(ss, lang_code, ','))
			lang_codes.push_back(lang_code);
	}

	com_subs.push_back("Auto");
	com_subs.push_back("vtt");
	com_subs.push_back("srt");
	const auto &current = bottom.sub_format.empty() ? conf.sub_format : bottom.sub_format;
	com_subs.option(current == "srt" ? 2 : current == "vtt" ? 1 : 0);

	lb_lang.auto_draw(false);
	lb_lang.append({l10n::tr("Author and audio language"), l10n::tr("Other subtitles")});
	for(const auto &track : subtitle_list::list(vidinfo, conf.subtitle_filter, {lang_codes.begin(), lang_codes.end()}, l10n::tr))
	{
		auto group = lb_lang.at(track.primary ? 1 : 2);
		group.push_back(" " + track.label);
		group.back().value(track.code);
		if(track.checked) group.back().check(true);
	}
	lb_lang.auto_draw(true);

	if(lb_lang.item_count())
	{
		fm.get_place().field_display("msg_row", false);
		fm.get_place().field_display("msg_spacer", false);
	}
	else
	{
		if(!conf.sub_format.empty() || !conf.sub_langs.empty())
			fm.get_place().field_display("cb_row", true);
		else fm.get_place().field_display("spacer4", false);
		fm.get_place().field_display("spacer1", false);
		fm.get_place().field_display("spacer2", false);
		fm.get_place().field_display("spacer3", false);
		fm.get_place().field_display("fmt_row", false);
		fm.get_place().field_display("cb_row", false);
		btn_ok.enable(false);
		fm.get_place().field_display("help_row", false);
	}

	lb_lang.events().selected([&](const arg_listbox &arg)
	{
		if(arg.item.selected())
			arg.item.check(!arg.item.checked()).select(false);
	});

	lb_lang.events().resized([&](const arg_resized &arg)
	{
		nana::paint::graphics g {{100, 100}};
		g.typeface(lb_lang.typeface());
		const auto text_height {g.text_extent_size("mm").height};
		const auto item_height {text_height + lb_lang.scheme().item_height_ex};
		const bool scroll_bar {(lb_lang.item_count() + 2) * item_height > lb_lang.size().height};
		lb_lang.column_at(0).width(arg.width - util::scale(5) - (scroll_bar ? util::scale(16) : 0));
	});

	btn_ok.events().click([&]
	{
		conf.cb_sub_selection = cb_sub_selection.checked();
		const std::string format = com_subs.option() ? com_subs.caption() : "";
		std::string langs;
		for(auto category : {1, 2})
			for(auto &ip : lb_lang.at(category))
			{
				if(!ip.checked()) continue;
				if(!langs.empty()) langs += ',';
				langs += ip.value<std::string>();
			}
		const auto choice = langs.empty() ? std::string {gui_bottom::match_audio} : langs;
		if(!conf.common_dl_options && lbq.selected().empty())
		{
			bottom.sub_format = format;
			bottom.sub_langs = choice;
		}
		else
		{
			set_media_option(&gui_bottom::sub_format, format);
			set_media_option(&gui_bottom::sub_langs, choice);
		}
		if(conf.cb_sub_selection)
		{
			conf.sub_format = format;
			conf.sub_langs = langs;
		}
		queue_save_data();
		fm.close();
	});

	btn_cancel.events().click([&]
	{
		fm.close();
	});

	fm.theme_callback([&](bool dark)
	{
		apply_theme(dark);
		fm.bgcolor(theme::fmbg);
		return false;
	});

	if(conf.cbtheme == 2)
		fm.system_theme(true);
	else fm.dark_theme(conf.cbtheme == 0);
	api::track_window_size(fm, fm.size(), false);

	fm.collocate();

	const auto min_w {l_info.size().width + util::scale(75)};
	const auto cur_size {fm.size()};
	if(min_w > cur_size.width)
		fm.center(min_w, cur_size.height, false);

	fm.modality();
}