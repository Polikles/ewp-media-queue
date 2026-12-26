#include "../gui.hpp"


bool GUI::warn_locked(const std::wstring &key)
{
	if(!bottoms.contains(key)) return false;
	const auto &job = bottoms.at(key);
	if(!job.pending_start && !job.started) return false;
	::widgets::msgbox message {*this, l10n::tr("Download options locked")};
	message.icon(MB_ICONINFORMATION) << l10n::tr("This item is waiting for a download slot or is already running.\n\n"
		"Stop this item first, then choose Select formats again. Other downloads can continue.");
	message();
	return true;
}

void GUI::fm_formats()
{
	using namespace nana;
	using ::widgets::theme;
	if(!bottoms.contains(qurl) || loading_cached_items) return;
	auto &job = bottoms.at(qurl);
	if(warn_locked(qurl)) return;
	const auto item = lbq.item_from_value(qurl);
	if(item == lbq.empty_item || !queue_options_editable(item)) return;
	const bool manual = job.queue_info_ready && ((job.vidinfo.contains("formats") &&
		job.vidinfo["formats"].is_array() && !job.vidinfo["formats"].empty()) ||
		(job.is_scplaylist && job.btnfmt_visible()));
	bool streams = false;
	themed_form fm {nullptr, *this, {}, appear::decorate{}};
	fm.center(526, 361);
	fm.caption(title + l10n::tr(" - Select formats"));
	fm.bgcolor(theme::fmbg);
	fm.div(R"(vert margin=20
		<heading weight=29> <weight=12>
		<weight=31 <output_label weight=145> <weight=14> <mode>> <weight=10>
		<weight=31 <height_label weight=145> <weight=14> <video_height>> <weight=10>
		<weight=31 <file_label weight=145> <weight=14> <file>> <weight=10>
		<weight=31 <quality_label weight=145> <weight=14> <quality>> <weight=13>
		<hint weight=50> <>
		<weight=35 <streams weight=190> <> <cancel weight=104> <weight=10> <apply weight=112>>
	)");
	::widgets::Label heading {fm, l10n::tr("Download format")}, label {fm, l10n::tr("Output")}, limit {fm, l10n::tr("Max height")},
		video {fm, l10n::tr("Video container")}, audio {fm, l10n::tr("MP3 quality")}, hint {fm, ""};
	::widgets::Combox mode {fm}, height {fm}, file {fm}, quality {fm};
	::widgets::Button detail {fm, l10n::tr("Advanced streams...")}, cancel {fm, l10n::tr("Cancel")}, apply {fm, l10n::tr("Apply")};
	fm["heading"] << heading;
	fm["output_label"] << label; fm["mode"] << mode;
	fm["height_label"] << limit; fm["video_height"] << height;
	fm["file_label"] << video; fm["file"] << file;
	fm["quality_label"] << audio; fm["quality"] << quality;
	fm["hint"] << hint;
	fm["streams"] << detail; fm["cancel"] << cancel; fm["apply"] << apply;
	const paint::font body {::widgets::queue_font, 10, {500}};
	for(auto l : {&heading, &label, &limit, &video, &audio, &hint})
	{
		l->typeface(body);
		l->text_align(align::left, align_v::center);
	}
	heading.typeface(paint::font_info {::widgets::queue_font, 13, {600}});
	if(conf.common_dl_options) heading.caption(l10n::tr("Shared download format"));
	for(auto box : {&mode, &height, &file, &quality})
	{
		box->editable(false);
		box->typeface(body);
	}
	for(auto text : mode_names) mode.push_back(text);
	for(auto value : heights) height.push_back(height_name(value));
	for(auto text : containers) file.push_back(text);
	for(auto text : qualities) quality.push_back(text);
	mode.option(static_cast<unsigned>(job.mode));
	auto it = std::find(heights.begin(), heights.end(), job.max_height);
	height.option(it == heights.end() ? 0 : it - heights.begin());
	file.option(job.container);
	quality.option(job.quality);
	auto update = [&]
	{
		const auto chosen = static_cast<output_mode>(mode.option());
		height.enabled(includes_video(chosen));
		file.enabled(includes_video(chosen));
		quality.enabled(chosen == output_mode::mp3 || chosen == output_mode::video_mp3 ||
			chosen == output_mode::video_original);
		if(job.using_custom_fmt()) hint.caption(l10n::tr("Custom format arguments override this selection. Edit them in advanced settings."));
		else if(includes_video(chosen) && file.option() == 0)
			hint.caption(l10n::tr("Automatic can produce MP4 or WebM. Choose MP4 for a consistent movie container."));
		else if(chosen == output_mode::video_original) hint.caption(l10n::tr("Keep the movie with sound. Save its audio separately, using MP3 only if copying fails."));
		else if(has_companion(chosen)) hint.caption(l10n::tr("Save a movie with sound and a separate audio file from the same download."));
		else if(includes_video(chosen)) hint.caption(l10n::tr("Video includes sound. A height limit picks the best available version at or below it."));
		else if(chosen == output_mode::original_audio) hint.caption(l10n::tr("Copy the original audio stream when possible. Otherwise convert it to MP3."));
		else if(chosen == output_mode::subtitles) hint.caption(l10n::tr("Choose subtitle tracks from Select subtitles. The default follows the audio language."));
		else hint.caption(l10n::tr("Save only the audio track."));
	};
	mode.events().selected(update);
	file.events().selected(update);
	update();
	detail.enable(manual);
	detail.events().click([&] { streams = true; fm.close(); });
	cancel.events().click([&] { fm.close(); });
	apply.primary(true);
	apply.events().click([&]
	{
		if(warn_locked(qurl)) return;
		const auto selected = static_cast<output_mode>(mode.option());
		auto set = [&](auto field, auto value)
		{
			if(conf.common_dl_options) set_media_option(field, value);
			else job.*field = value;
		};
		set(&gui_bottom::mode, selected);
		set(&gui_bottom::use_strfmt, false);
		if(includes_video(selected))
		{
			set(&gui_bottom::max_height, heights.at(height.option()));
			set(&gui_bottom::container, static_cast<unsigned>(file.option()));
		}
		if(quality.enabled()) set(&gui_bottom::quality, static_cast<unsigned>(quality.option()));
		conf.mode = selected;
		bottoms.show(qurl);
		update_queue_size();
		queue_save_data();
		fm.close();
	});
	fm.theme_callback([&](bool) { fm.bgcolor(theme::fmbg); fm.refresh_widgets(); return false; });
	if(conf.cbtheme == 2) fm.system_theme(true);
	else fm.dark_theme(conf.cbtheme == 0);
	fm.collocate();
	fm.modality();
	if(streams && !g_exiting && bottoms.contains(qurl)) fm_streams();
}


void GUI::fm_streams()
{
	using namespace nana;
	using ::widgets::theme;
	auto url {qurl};
	auto &bottom {bottoms.at(url)};
	auto &vidinfo {bottom.is_scplaylist ? bottom.playlist_info["entries"][0] : bottom.vidinfo};

	themed_form fm {nullptr, *this, {}, appear::decorate<appear::minimize, appear::sizable>{}};
	fm.caption(title + l10n::tr(" - manual selection of formats"));
	fm.bgcolor(theme::fmbg);
	fm.snap(conf.cbsnap);
	fm.div(R"(
			vert margin=20
				<info weight=180 
					<switchable weight=320 <thumb> <thumb_label>> <weight=20>
					<vert
						<l_title weight=27> <weight=10>
						<sep1 weight=3> <weight=10>
						<weight=28 <l_dur weight=45%> <weight=10> <l_durtext> >
						<weight=28 <l_chap weight=45%> <weight=10> <l_chaptext> >
						<weight=28 <l_upl weight=45%> <weight=10> <l_upltext> >
						<weight=28 <l_date weight=45%> <weight=10> <l_datetext> > <weight=15>
						<sep2 weight=3>
					>
				>
				<weight=20> <cb_streams weight=25>
				<weight=20> <list> <weight=20>
				<weight=35 <><btncancel weight=420> <weight=20> <btnok weight=420><>>
		)");

	::widgets::Title l_title {fm};
	::widgets::Label l_dur {fm, l10n::tr("Duration:")}, l_chap {fm, l10n::tr("Chapters:")},
		l_upl {fm, l10n::tr("Uploader:")}, l_date {fm, l10n::tr("Upload date:")};
	::widgets::Text l_durtext {fm, ""}, l_chaptext {fm, ""}, l_upltext {fm, ""}, l_datetext {fm, ""};
	nana::picture thumb {fm};
	::widgets::thumb_label thumb_label {fm};
	::widgets::Separator sep1 {fm}, sep2 {fm};
	::widgets::cbox cb_streams {fm, l10n::tr("Select multiple audio formats to merge into .mkv file as audio tracks "
		"(this passes --audio-multistreams to yt-dlp)")};
	::widgets::Listbox list {fm, nullptr, true};
	::widgets::Button btnok {fm, l10n::tr("Use the selected format(s)")}, btncancel {fm, l10n::tr("Let yt-dlp choose the best formats (default)")};

	fm["l_title"] << l_title;
	fm["l_dur"] << l_dur;
	fm["l_durtext"] << l_durtext;
	fm["l_chap"] << l_chap;
	fm["l_chaptext"] << l_chaptext;
	fm["l_upl"] << l_upl;
	fm["l_upltext"] << l_upltext;
	fm["l_date"] << l_date;
	fm["l_datetext"] << l_datetext;
	fm["thumb"] << thumb;
	fm["thumb_label"] << thumb_label;
	fm["sep1"] << sep1;
	fm["sep2"] << sep2;
	fm["cb_streams"] << cb_streams;
	fm["list"] << list;
	fm["btncancel"] << btncancel;
	fm["btnok"] << btnok;

	thumb.stretchable(true);
	cb_streams.check(conf.audio_multistreams);

	list.sortable(false);
	list.checkable(true);
	list.enable_single(true, false);
	list.scheme().text_margin = dpi_scale(10) + (api::screen_dpi(true) > 96) * 4;
	list.append_header("format", dpi_scale(280));
	list.append_header("acodec", dpi_scale(90));
	list.append_header("vcodec", dpi_scale(90));
	list.append_header("ext", dpi_scale(50));
	list.append_header("fps", dpi_scale(32));
	list.append_header("ch", dpi_scale(50));
	list.append_header("vbr", dpi_scale(40));
	list.append_header("abr", dpi_scale(40));
	list.append_header("tbr", dpi_scale(40));
	list.append_header("asr", dpi_scale(50));
	list.append_header(l10n::tr("filesize"), dpi_scale(160));

	list.events().selected([&](const arg_listbox &arg)
	{
		if(arg.item.selected())
			arg.item.check(!arg.item.checked()).select(false);
	});

	list.events().mouse_down([&](const arg_mouse &arg)
	{
		if(conf.audio_multistreams)
		{
			auto pos {list.cast({arg.pos.x, arg.pos.y})};
			if(pos.is_category() && list.at(pos.cat).text() == l10n::tr("Audio only"))
			{
				list.auto_draw(false);
				for(auto ip : list.at(pos.cat))
					ip.check(!ip.checked());
				list.auto_draw(true);
			}
		}
	});

	list.events().checked([&](const arg_listbox &arg)
	{
		auto item {arg.item};
		auto pos {item.pos()};

		if(item.checked())
		{
			list.auto_draw(false);
			if(pos.cat == 0)
			{
				for(auto ip : list.at(0))
					if(ip != item)
						ip.check(false);
				if(list.size_categ() == 3)
					for(auto ip : list.at(2))
						ip.check(false);
				if(list.size_categ() > 1 && (!conf.audio_multistreams || list.at(1).text() == l10n::tr("Video only")))
					for(auto ip : list.at(1))
						ip.check(false);
			}
			else if(list.size_categ() > 1)
			{
				if(list.at(pos.cat).text() == l10n::tr("Video only"))
				{
					for(auto ip : list.at(0))
						ip.check(false);
					for(auto ip : list.at(2))
						if(ip != item)
							ip.check(false);
				}
				else if(!conf.audio_multistreams)
				{
					for(auto ip : list.at(1))
						if(ip != item)
							ip.check(false);
					for(auto ip : list.at(0))
						if(ip != item)
							ip.check(false);
				}
			}
			list.auto_draw(true);
		}
		btnok.enable(!list.checked().empty());
	});

	cb_streams.events().checked([&]
	{
		conf.audio_multistreams = cb_streams.checked();
		if(!conf.audio_multistreams && list.size_categ() > 1 && list.at(1).text() == l10n::tr("Audio only"))
		{
			list.auto_draw(false);
			int count {0};
			for(auto ip : list.at(0))
				if(ip.checked())
				{
					count++;
					break;
				}
			for(auto ip : list.at(1))
				if(ip.checked())
				{
					if(!count)
					{
						count++;
						continue;
					}
					ip.check(false);
				}
			list.auto_draw(true);
		}
	});

	btncancel.events().click([&]
	{
		auto &bottom {bottoms.current()};
		std::string format_id {"---"}, format_note {"---"}, ext {"---"}, filesize {"---"};
		if(bottom.use_strfmt)
		{
			if(bottom.vidinfo_contains("format_id"))
				format_id = bottom.vidinfo["format_id"];
			if(bottom.vidinfo_contains("resolution"))
				format_note = bottom.vidinfo["resolution"];
			else if(bottom.vidinfo_contains("format_note"))
				format_note = bottom.vidinfo["format_note"];
			if(bottom.vidinfo_contains("ext"))
				ext = bottom.vidinfo["ext"];
			if(bottom.vidinfo_contains("filesize"))
			{
				auto fsize {bottom.vidinfo["filesize"].get<std::uint64_t>()};
				filesize = util::int_to_filesize(fsize, false);
			}
			else if(bottom.vidinfo_contains("filesize_approx"))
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
			lbq.item_from_value(url).text(5, format_id);
			lbq.item_from_value(url).text(6, format_note);
			lbq.item_from_value(url).text(7, ext);
			lbq.item_from_value(url).text(8, filesize);
		}
		bottom.use_strfmt = false;
		fm.close();
	});

	auto get_int = [](const nlohmann::json &j, const std::string &key) -> std::string
	{
		return (j.contains(key) && j[key] != nullptr) ? std::to_string(j[key].get<std::uint64_t>()) : "---";
	};

	auto get_string = [](const nlohmann::json &j, const std::string &key) -> std::string
	{
		return (j.contains(key) && j[key] != nullptr) ? j[key].get<std::string>() : "---";
	};

	btnok.events().click([&]
	{
		auto &bottom {bottoms.current()};
		auto &strfmt {bottom.strfmt}, &fmt1 {bottom.fmt1}, &fmt2 {bottom.fmt2};
		fmt1.clear();
		fmt2.clear();

		size_t vidcat {0};
		if(list.size_categ() == 3)
			vidcat = 2;
		else if(list.size_categ() == 2 && list.at(1).text() == l10n::tr("Video only"))
			vidcat = 1;

		bool mergeall {false};
		if(vidcat == 2)
		{
			size_t cnt {0};
			for(const auto ip : list.at(1))
				if(ip.checked())
					cnt++;
			if(list.at(1).size() == cnt)
			{
				fmt2 = L"mergeall";
				mergeall = true;
			}
		}

		auto sel {list.checked()};
		for(const auto &pos : sel)
		{
			auto &val {list.at(pos).value<std::wstring>()};
			if(pos.cat == vidcat || pos.cat == 0)
			{
				fmt1 = val;
				if(mergeall) break;
			}
			else if(!mergeall)
			{
				if(!fmt2.empty())
					fmt2 += '+';
				fmt2 += val;
			}
		}
		strfmt = fmt1;
		if(!fmt2.empty())
		{
			if(!strfmt.empty())
				strfmt += L'+';
			strfmt += fmt2;
		}

		conf.fmt1 = fmt1;
		conf.fmt2 = fmt2;

		if(sel.size() == 1)
		{
			auto item {lbq.item_from_value(url)};
			auto it {std::find_if(vidinfo["formats"].begin(), vidinfo["formats"].end(), [&](const auto &el)
			{
				return el["format_id"].get<std::string>() == nana::to_utf8(strfmt);
			})};
			std::string fsize {"---"}, fmt_note, ext, fmtid;
			if(it != vidinfo["formats"].end())
			{
				auto &fmt {*it};
				if(fmt.contains("filesize") && fmt["filesize"] != nullptr)
					fsize = util::int_to_filesize(fmt["filesize"].get<std::uint64_t>(), false);
				else if(fmt.contains("filesize_approx") && fmt["filesize_approx"] != nullptr)
					fsize = util::int_to_filesize(fmt["filesize_approx"].get<std::uint64_t>(), false);
				if(list.at(sel.front().cat).text() == l10n::tr("Audio only"))
					fmt_note = get_string(fmt, "format_note");
				else fmt_note = get_string(fmt, "resolution");
				ext = get_string(fmt, "ext");
				fmtid = get_string(fmt, "format_id");
				item.text(5, fmtid);
				item.text(6, fmt_note);
				item.text(7, ext);
				if(fsize != "---")
					fsize = '~' + fsize;
				item.text(8, fsize);
			}
		}
		else
		{
			auto item {lbq.item_from_value(url)};
			auto begin {vidinfo["formats"].begin()}, end {vidinfo["formats"].end()};
			auto it1 {std::find_if(begin, end, [&](const auto &el)
			{
				return el["format_id"].get<std::string>() == nana::to_utf8(fmt1);
			})};
			auto it2 {std::find_if(begin, end, [&](const auto &el)
			{
				return el["format_id"].get<std::string>() == nana::to_utf8(fmt2.substr(0, fmt2.find('+')));
			})};

			if(it1 != end && it2 != end)
			{
				std::string fsize, fsize1 {"---"}, fsize2 {"---"}, fmt_note, ext;
				std::uint64_t size1 {0}, size2 {0};
				if(it1->contains("filesize") && (*it1)["filesize"] != nullptr)
					size1 = (*it1)["filesize"].get<std::uint64_t>();
				else if(it1->contains("filesize_approx") && (*it1)["filesize_approx"] != nullptr)
					size1 = (*it1)["filesize_approx"].get<std::uint64_t>();
				fmt_note = get_string(*it1, "resolution");
				ext = get_string(*it1, "ext");
				if(size1) fsize1 = util::int_to_filesize(size1, false);

				if(it2->contains("filesize") && (*it2)["filesize"] != nullptr)
					size2 = (*it2)["filesize"].get<std::uint64_t>();
				else if(it2->contains("filesize_approx") && (*it2)["filesize_approx"] != nullptr)
					size2 = (*it2)["filesize_approx"].get<std::uint64_t>();
				if(size2) fsize2 = util::int_to_filesize(size2, false);
				if(size1 && size2)
					fsize = '~' + util::int_to_filesize(size1 + size2, false);
				else fsize = "---";

				item.text(5, strfmt);
				item.text(6, fmt_note);
				item.text(7, ext);
				item.text(8, fsize);
			}
		}

		bottom.use_strfmt = true;
		bottom.mode = output_mode::video;
		bottom.max_height = 0;
		bottoms.show(url);
		if(bottom.using_custom_fmt())
		{
			::widgets::msgbox mbox {fm, l10n::tr("Warning: conflicting -f arguments")};
			std::string text {l10n::tr("The \"Custom arguments\" checkbox is checked, and \"-f\" is present as a custom argument.\n\n"
				"If you don't uncheck that checkbox, the \"-f\" custom argument will override the selection you have made here.")};
			mbox.icon(nana::msgbox::icon_warning);
			(mbox << text)();
		}
		fm.close();
	});

	btnok.enabled(false);
	thumb.transparent(true);

	std::string thumb_url, title {l10n::tr("[title missing]")};
	if(bottom.vidinfo_contains("title"))
		title = vidinfo["title"];
	if(!bottom.is_ytlink)
	{
		if(bottom.vidinfo_contains("thumbnail"))
			thumb_url = vidinfo["thumbnail"];
		thumb.stretchable(true);
		thumb.align(align::center, align_v::center);
	}
	else
	{
		auto it {std::find_if(vidinfo["thumbnails"].begin(), vidinfo["thumbnails"].end(), [](const auto &el)
		{
			return el["url"].get<std::string>().rfind("mqdefault.jpg") != -1;
		})};

		if(it == vidinfo["thumbnails"].end())
			it = std::find_if(vidinfo["thumbnails"].begin(), vidinfo["thumbnails"].end(), [](const auto &el)
		{
			return el["url"].get<std::string>().rfind("mqdefault_live.jpg") != -1;
		});

		if(it != vidinfo["thumbnails"].end())
			thumb_url = (*it)["url"];
	}

	l_title.caption(title);
	list.append({l10n::tr("Audio only"), l10n::tr("Video only")});

	int dur {0};
	bool live {bottom.vidinfo_contains("is_live") && bottom.vidinfo["is_live"] ||
			bottom.vidinfo_contains("live_status") && bottom.vidinfo["live_status"] == "is_live"};
	if(!live && bottom.vidinfo_contains("duration"))
		dur = vidinfo["duration"];
	int hr {(dur / 60) / 60}, min {(dur / 60) % 60}, sec {dur % 60};
	if(dur < 60) sec = dur;
	std::string durstr {live ? "live" : "---"};
	if(dur)
	{
		std::stringstream ss;
		ss.width(2);
		ss.fill('0');
		if(hr)
		{
			ss << min;
			durstr = std::to_string(hr) + ':' + ss.str();
			ss.str("");
			ss.width(2);
			ss.fill('0');
		}
		else durstr = std::to_string(min);
		ss << sec;
		durstr += ':' + ss.str();
	}
	else if(bottom.vidinfo_contains("duration_string"))
		durstr = vidinfo["duration_string"];
	l_durtext.caption(durstr);

	std::string strchap;
	if(bottom.vidinfo_contains("chapters"))
		strchap = std::to_string(vidinfo["chapters"].size());
	if(strchap.empty() || strchap == "0")
		l_chaptext.caption(l10n::tr("none"));
	else l_chaptext.caption(strchap);

	if(bottom.vidinfo_contains("uploader"))
		l_upltext.caption(std::string {vidinfo["uploader"]});
	else l_upltext.caption("---");

	std::string strdate {"---"};
	if(bottom.vidinfo_contains("upload_date"))
	{
		strdate = vidinfo["upload_date"];
		strdate = strdate.substr(0, 4) + '-' + strdate.substr(4, 2) + '-' + strdate.substr(6, 2);
	}
	l_datetext.caption(strdate);

	if(!thumb_url.empty())
	{
		thr_thumb = std::thread([&]
		{
			thumbthr_working = true;
			std::string error;
			auto thumb_jpg {util::get_inet_res(thumb_url, &error)};
			if(!thumb_jpg.empty())
			{
				paint::image img;
				img.open(thumb_jpg.data(), thumb_jpg.size());
				if(img.empty())
				{
					std::string ext;
					auto pos {thumb_url.rfind('.')};
					if(pos != -1)
					{
						auto idx {pos};
						while(++idx < thumb_url.size() && isalpha(thumb_url[idx]));
						ext = thumb_url.substr(pos, idx-pos);
					}
					if(ext.empty())
						thumb_label.caption(l10n::tr("thumbnail format unsupported"));
					else thumb_label.caption(l10n::tr("thumbnail format unsupported\n(") + ext + ')');
					fm.get_place().field_display("thumb_label", true);
					fm.collocate();
				}
				else if(thumbthr_working)
					thumb.load(img);
				thumbthr_working = false;
				if(thr_thumb.joinable())
					thr_thumb.detach();
			}
			else
			{
				if(error.empty())
					thumb_label.caption(l10n::tr("error downloading thumbnail"));
				else thumb_label.caption(error);
				fm.get_place().field_display("thumb_label", true);
				fm.collocate();
			}
		});
	}
	else
	{
		thumb_label.caption(l10n::tr("thumbnail not available"));
		fm.get_place().field_display("thumb_label", true);
		fm.collocate();
	}

	std::string format_id1, format_id2;
	if(bottom.vidinfo_contains("format_id"))
	{
		std::string format_id {vidinfo["format_id"]};
		auto pos(format_id.find('+'));
		if(pos != -1)
		{
			format_id1 = format_id.substr(0, pos);
			format_id2 = format_id.substr(pos + 1);
		}
		else format_id1 = format_id;
	}

	list.auto_draw(false);
	std::vector<bool> colmask(11, false);
	for(auto &fmt : vidinfo["formats"])
	{
		std::string format {fmt["format"]}, acodec, vcodec, ext, fps, chan, vbr, abr, tbr, asr, filesize {"---"};
		if(format.find("storyboard") == -1)
		{
			abr = get_int(fmt, "abr");
			vbr = get_int(fmt, "vbr");
			tbr = get_int(fmt, "tbr");
			asr = get_int(fmt, "asr");
			fps = get_int(fmt, "fps");
			chan = get_int(fmt, "audio_channels");
			ext = get_string(fmt, "ext");
			acodec = get_string(fmt, "acodec");
			vcodec = get_string(fmt, "vcodec");
			if(fmt.contains("filesize") && fmt["filesize"] != nullptr)
				filesize = util::int_to_filesize(fmt["filesize"].get<std::uint64_t>(), conf.cb_formats_fsize_bytes);
			else if(fmt.contains("filesize_approx") && fmt["filesize_approx"] != nullptr)
				filesize = "~" + util::int_to_filesize(fmt["filesize_approx"].get<std::uint64_t>(), conf.cb_formats_fsize_bytes);
			unsigned catidx {0};
			if(acodec == "none")
				catidx = 2; // video only
			else if(vcodec == "none")
				catidx = 1; // audio only
			//if(catidx == 0 && fmt.contains("language") && fmt["language"].is_string())
			//	format += " (" + fmt["language"].get<std::string>() + ")";
			list.at(catidx).append({format, acodec, vcodec, ext, fps, chan, vbr, abr, tbr, asr, filesize});
			auto idstr {to_wstring(fmt["format_id"].get<std::string>())};
			auto item {list.at(catidx).back()};
			item.value(idstr);
			if(conf.audio_multistreams)
			{
				using namespace std;
				wstringstream ss {conf.fmt2};
				vector<wstring> ids;
				wstring fmt;
				while(getline(ss, fmt, L'+'))
					ids.push_back(fmt);
				if(find(ids.begin(), ids.end(), idstr) != ids.end() || idstr == conf.fmt1)
					list.at(catidx).back().select(true);
			}
			else if(idstr == conf.fmt1 || idstr == conf.fmt2)
				list.at(catidx).back().select(true);
			if(!format_id1.empty() && format_id1 == to_utf8(idstr))
				item.text(0, format + " *");
			if(!format_id2.empty() && format_id2 == to_utf8(idstr))
				item.text(0, format + " *");
			for(int n {1}; n < 11; n++)
			{
				const auto text {item.text(n)};
				if(!colmask[n] && text != "---" && text != "none")
					colmask[n] = true;
			}
		}
	}

	for(int n {1}; n < 11; n++)
		list.column_at(n).visible(colmask[n]);

	if(list.size_categ() == 3)
	{
		if(list.at(2).size() == 0)
			list.erase(2);
		if(list.at(1).size() == 0)
			list.erase(1);
	}

	list.refresh_theme();
	auto columns_width {list.fit_column_content()};
	list.auto_draw(true);

	fm.events().unload([&]
	{
		if(thr_thumb.joinable())
		{
			thumbthr_working = false;
			thr_thumb.detach();
		}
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
	fm.center(std::max((unsigned)util::scale(1000), columns_width + util::scale(41) + 25), util::scale(std::max(429.0 + list.item_count() * 20.5, double(600))), false);
	api::track_window_size(fm, dpi_scale_size(900, 600), false);

	fm.collocate();
	fm.modality();
}
