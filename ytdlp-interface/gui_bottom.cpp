#include "gui.hpp"
#include <nana/gui/filebox.hpp>
#include <limits>


namespace
{
	std::optional<std::uint64_t> media_bytes(const nlohmann::json &media)
	{
		for(const auto *key : {"filesize", "filesize_approx"})
		{
			const auto size {media.find(key)};
			if(size == media.end() || !size->is_number())
				continue;
			if(size->is_number_unsigned() && size->get<std::uint64_t>() > 0)
				return size->get<std::uint64_t>();
			const auto number {size->get<double>()};
			if(number >= 1 && number < static_cast<double>((std::numeric_limits<std::uint64_t>::max)()))
				return static_cast<std::uint64_t>(number);
		}
		return std::nullopt;
	}
}


std::optional<std::uint64_t> GUI::gui_bottom::estimated_media_bytes() const
{
	if(!queue_info_ready || is_playlist() || is_ytchan || is_bcchan || !playlist_info.empty() ||
		(cbargs && !argset.empty()) || mode == output_mode::mp3 || mode == output_mode::subtitles || !sections.empty() ||
		com_chap == 2 || (conf.cb_sblock_remove && !conf.sblock_remove.empty()))
		return std::nullopt;

	std::uint64_t total {0};
	auto add_format_size = [&](const nlohmann::json &format)
	{
		const auto size {media_bytes(format)};
		if(!size || *size > (std::numeric_limits<std::uint64_t>::max)() - total)
			return false;
		total += *size;
		return true;
	};

	if(audio_only() || max_height)
	{
		const auto formats {vidinfo.find("formats")};
		if(formats == vidinfo.end() || !formats->is_array())
			return std::nullopt;

		// yt-dlp returns formats in ascending preference order. Mirror ba/b and the capped video selector.
		const nlohmann::json *audio {}, *video {}, *combined {};
		for(auto it = formats->rbegin(); it != formats->rend(); ++it)
		{
			const bool has_audio = it->contains("acodec") && (*it)["acodec"].is_string() && (*it)["acodec"] != "none";
			const bool has_video = it->contains("vcodec") && (*it)["vcodec"].is_string() && (*it)["vcodec"] != "none";
			if(has_audio && !has_video && !audio)
				audio = &*it;
			if(has_video && (audio_only() || (it->contains("height") && (*it)["height"].is_number() && (*it)["height"] <= max_height)))
			{
				if(!video) video = &*it;
				if(has_audio && !combined) combined = &*it;
			}
		}
		if(audio_only())
		{
			if(!audio) audio = combined;
			if(mode == output_mode::original_audio)
				return audio && audio != combined ? media_bytes(*audio) : std::nullopt;
			if(!vidinfo.contains("duration") || !vidinfo["duration"].is_number())
				return std::nullopt;
			// Estimate 16-bit PCM, using a 48 kHz stereo fallback when the source omits audio metadata.
			auto field = [&](const char *key, double fallback)
			{
				return audio && audio->contains(key) && (*audio)[key].is_number() && (*audio)[key] > 0
					? (*audio)[key].get<double>() : fallback;
			};
			const double bytes = vidinfo["duration"].get<double>() * field("asr", 48000) * field("audio_channels", 2) * 2;
			if(bytes > 0 && bytes < static_cast<double>((std::numeric_limits<std::uint64_t>::max)()))
				return static_cast<std::uint64_t>(bytes) + 44;
			return std::nullopt;
		}
		if(!audio || video == combined)
			return combined ? media_bytes(*combined) : std::nullopt;
		if(!video || !add_format_size(*video) || !add_format_size(*audio))
			return std::nullopt;
	}
	else
	if(!use_strfmt)
	{
		const auto requested {vidinfo.find("requested_formats")};
		if(requested == vidinfo.end() || !requested->is_array() || requested->empty())
			return media_bytes(vidinfo);
		for(const auto &format : *requested)
			if(!add_format_size(format))
				return media_bytes(vidinfo);
	}
	else
	{
		const auto formats {vidinfo.find("formats")};
		if(formats == vidinfo.end() || !formats->is_array())
			return std::nullopt;

		const auto selector {nana::to_utf8(strfmt)};
		std::istringstream format_ids {selector};
		std::string id;
		while(std::getline(format_ids, id, '+'))
		{
			if(id == "mergeall")
			{
				for(const auto &format : *formats)
					if(format.contains("vcodec") && format["vcodec"] == "none" &&
						format.contains("acodec") && format["acodec"].is_string() && format["acodec"] != "none" &&
						!add_format_size(format))
						return std::nullopt;
				continue;
			}
			const auto format {std::find_if(formats->begin(), formats->end(), [&](const auto &candidate)
			{
				return candidate.contains("format_id") && candidate["format_id"] == id;
			})};
			if(format == formats->end() || !add_format_size(*format))
				return std::nullopt;
		}
	}
	return total ? std::optional {total} : std::nullopt;
}


void GUI::show_btncopy(bool show)
{
	auto &plc {get_place()};
	plc.field_display("btncopy", show);
	plc.field_display("btncopy_spacer", show);
	plc.collocate();
}


void GUI::show_btnfmt(bool show)
{
	if(std::this_thread::get_id() == main_thread_id)
	{
		if(!conf.common_dl_options && lbq.selected().size() > 1)
			show = false;
		auto &plc {get_place()};
		plc.field_display("btn_ytfmtlist", show);
		plc.field_display("ytfm_spacer", show);
		plc.collocate();
	}
	else PostMessage(hwnd, WM_SHOW_BTNFMT, show, 0);
}


fs::path GUI::gui_bottom::file_path()
{
	if(!printed_path.empty())
	{
		if(printed_path.extension().string() != "NA")
		{
			if(fs::exists(printed_path))
				return printed_path;
		}
		if(!merger_path.empty())
		{
			printed_path.replace_extension(merger_path.extension());
			if(fs::exists(printed_path))
				return printed_path;
			if(!download_path.empty())
			{
				printed_path.replace_extension(download_path.extension());
				if(fs::exists(printed_path))
					return printed_path;
			}
			if(vidinfo_contains("ext"))
			{
				std::string ext {vidinfo["ext"]};
				printed_path.replace_extension(ext);
				if(fs::exists(printed_path))
					return printed_path;
			}
		}
	}

	if(!merger_path.empty() && fs::exists(merger_path))
		return merger_path;
	if(!download_path.empty() && fs::exists(download_path))
		return download_path;

	fs::path file;
	if(vidinfo_contains("filename"))
		file = fs::u8path(vidinfo["filename"].get<std::string>());

	if(!file.empty())
	{
		file = outpath / file;
		if(!fs::exists(file))
		{
			if(cbargs && argset.find("-f ") != -1)
			{
				auto pos {argset.find("-f ")};
				if(pos != -1)
				{
					pos += 1;
					while(pos < argset.size() && isspace(argset[++pos]));
					std::string num;
					while(pos < argset.size())
					{
						char c {argset[pos++]};
						if(isdigit(c))
							num += c;
						else break;
					}
					if(!num.empty())
					{
						for(auto &fmt : vidinfo["formats"])
						{
							std::string format_id {fmt["format_id"]}, ext {fmt["ext"]};
							if(format_id == num)
							{
								file.replace_extension(ext);
								break;
							}
						}
						if(!fs::exists(file))
							file.clear();
					}
					else file.clear();
				}
				else file.clear();
			}
			else if(mode == output_mode::mp3 || mode == output_mode::wav)
			{
				file.replace_extension(mode == output_mode::mp3 ? "mp3" : "wav");
				if(!fs::exists(file))
					file.clear();
			}
			else if(use_strfmt)
			{
				using nana::to_utf8;
				std::string ext1, ext2, vcodec;
				for(auto &fmt : vidinfo["formats"])
				{
					std::string format_id {fmt["format_id"]}, ext {fmt["ext"]};
					if(ext1.empty() && format_id == to_utf8(fmt1))
					{
						ext1 = to_utf8(ext);
						if(fmt.contains("vcodec") && fmt["vcodec"] != "none")
							vcodec = fmt["vcodec"];
						if(fmt2.empty()) break;
					}
					else if(!fmt2.empty() && format_id == to_utf8(fmt2))
					{
						ext2 = to_utf8(ext);
						if(fmt.contains("vcodec") && fmt["vcodec"] != "none")
							vcodec = fmt["vcodec"];
						if(!ext1.empty()) break;
					}
				}
				if(ext2.empty())
					file.replace_extension(ext1);
				else
				{
					std::string ext;
					if(ext2 == "webm")
						ext = (ext1 == "webm" || ext1 == "weba") ? "webm" : "mkv";
					else if(ext1 == "webm" || ext1 == "weba")
						ext = vcodec.starts_with("av01") ? "webm" : "mkv";
					else ext = "mp4";
					file.replace_extension(ext);
				}
				if(!fs::exists(file))
					file.clear();
			}
			else file.clear();
		}
	}
	return file;
}


GUI::gui_bottom::gui_bottom(GUI &gui)
{
	using namespace nana;

	auto &conf {GUI::conf};
	pgui = &gui;

	auto prevbot {gui.bottoms.back()};
	if(prevbot)
		outpath = prevbot->outpath;
	else outpath = conf.outpath;

	if(prevbot)
	{
		com_chap = prevbot->com_chap;
		cbsubs = prevbot->cbsubs;
		cbthumb = prevbot->cbthumb;
		cbtime = prevbot->cbtime;
		cbkeyframes = prevbot->cbkeyframes;
		mode = prevbot->mode;
		max_height = prevbot->max_height;
		save_subs = prevbot->save_subs;
		cbargs = prevbot->cbargs;
		argset = prevbot->argset;
	}
	else
	{
		com_chap = conf.com_chap;
		cbsubs = conf.cbsubs;
		cbthumb = conf.cbthumb;
		cbtime = conf.cbtime;
		cbkeyframes = conf.cbkeyframes;
		mode = conf.mode;
		cbargs = conf.cbargs;
		argset = conf.argset;
	}
}


bool GUI::gui_bottom::browse_for_filename()
{
	nana::filebox fb {*pgui, false};
	fb.allow_multi_select(false);
	fb.title("Specify the name to give the downloaded file");
	if(outfile.empty())
	{
		if(!vidinfo.empty() && vidinfo_contains("_filename"))
		{
			std::string fname {vidinfo["_filename"]};
			if(vidinfo_contains("requested_formats") && vidinfo["requested_formats"].size() > 1)
			{
				auto pos {fname.rfind('.')};
				if(pos != -1)
					fname = fname.substr(0, pos);
			}
			fb.init_file(outpath / fname);
		}
		else fb.init_file(outpath / "type the file name here (this overrides the output template from settings)");
	}
	else fb.init_file(outpath / outfile.filename());
	auto res {fb()};
	if(res.size())
	{
		outfile = res.front();
		outpath = conf.outpath = outfile.parent_path();
		pgui->l_outpath.caption(outpath.u8string());
		pgui->l_outpath.tooltip("Custom file name:\n<bold>" + outfile.filename().string() +
			"</>\n(this overrides the output template from the settings)");
		if(conf.common_dl_options)
			pgui->bottoms.propagate_misc_options(*this);
		if(conf.outpaths.size() >= 11 && conf.outpaths.find(outpath) == conf.outpaths.end())
			conf.outpaths.erase(conf.outpaths.begin());
		conf.outpaths.insert(outpath);
		if(conf.cb_display_custom_filenames)
			pgui->lbq.item_from_value(url).text(2, outfile.filename().string());
		return true;
	}
	return false;
}


void GUI::gui_bottom::apply_playsel_string()
{
	auto &str {playsel_string};
	playlist_selection.assign(playlist_info["entries"].size(), false);

	auto pos0 {str.rfind('|')};
	if(pos0 != -1)
		str.erase(0, pos0 + 1);

	int a {0}, b {0};
	size_t pos {0}, pos1 {0};
	pos1 = str.find_first_of(L",:", pos);
	if(pos1 == -1)
		playlist_selection[stoi(str) - 1] = true;
	while(pos1 != -1)
	{
		a = stoi(str.substr(pos, pos1 - pos)) - 1;
		pos = pos1 + 1;
		if(str[pos1] == ',')
		{
			playlist_selection[a] = true;
			pos1 = str.find_first_of(L",:", pos);
			if(pos1 == -1)
				playlist_selection[stoi(str.substr(pos)) - 1] = true;
		}
		else // ':'
		{
			pos1 = str.find(',', pos);
			if(pos1 != -1)
			{
				b = stoi(str.substr(pos, pos1 - pos)) - 1;
				pos = pos1 + 1;
				pos1 = str.find_first_of(L",:", pos);
				if(pos1 == -1)
					playlist_selection[stoi(str.substr(pos)) - 1] = true;
			}
			else b = stoi(str.substr(pos)) - 1;

			for(auto n {a}; n <= b; n++)
				playlist_selection[n] = true;
		}
	}
}


int GUI::gui_bottom::playlist_selected()
{
	int cnt {0};
	for(auto el : playlist_selection)
		if(el) cnt++;
	return cnt;
}


bool GUI::gui_bottom::vidinfo_contains(std::string key)
{
	if(vidinfo.contains(key) && vidinfo[key] != nullptr)
		return true;
	return false;
}


void GUI::gui_bottom::from_json(const nlohmann::json &j)
{
	using nana::to_wstring;

	if(j.contains("vidinfo"))
	{
		vidinfo = j.at("vidinfo");
	}

	if(j.contains("playlist_source"))
	{
		const auto &source = j.at("playlist_source");
		playlist_source = {to_wstring(source.at("url").get<std::string>()), source.value("position", size_t{})};
	}
	if(j.contains("playlist_info"))
	{
		playlist_info = j.at("playlist_info");
		if(j.contains("playsel_string"))
		{
			playsel_string = to_wstring(j.at("playsel_string").get<std::string>());
			apply_playsel_string();
		}
		else playlist_selection.assign(playlist_info["entries"].size(), true);
	}
	if(j.contains("strfmt"))
	{
		strfmt = to_wstring(j.at("strfmt").get<std::string>());
		use_strfmt = j.at("use_strfmt");
	}
	if(j.contains("fmt1"))
		fmt1 = to_wstring(j.at("fmt1").get<std::string>());
	if(j.contains("fmt2"))
		fmt2 = to_wstring(j.at("fmt2").get<std::string>());
	if(j.contains("cmdinfo"))
		cmdinfo = to_wstring(j.at("cmdinfo").get<std::string>());
	if(j.contains("playlist_vid_cmdinfo"))
		playlist_vid_cmdinfo = to_wstring(j.at("playlist_vid_cmdinfo").get<std::string>());
	if(j.contains("idx_error"))
		idx_error = j.at("idx_error").get<int>();
	if(j.contains("is_yttab"))
		is_yttab = j.at("is_yttab");
	if(j.contains("is_ytplaylist"))
		is_ytplaylist = j.at("is_ytplaylist");
	if(j.contains("is_gen_playlist"))
		is_gen_playlist = j.at("is_gen_playlist");
	if(j.contains("output_buffer"))
		pgui->outbox.buffer(url, j.at("output_buffer").get<std::string>());
	if(j.contains("dlcmd"))
		pgui->outbox.commands[url] = j.at("dlcmd").get<std::string>();
	if(j.contains("media_title"))
		media_title = j.at("media_title").get<std::string>();
	if(j.contains("sub_format"))
		sub_format = j.at("sub_format").get<std::string>();
	if(j.contains("sub_langs"))
		sub_langs = j.at("sub_langs").get<std::string>();
	if(j.contains("outfile"))
	{
		outfile = fs::u8path(j.at("outfile").get<std::string>());
		outpath = outfile.parent_path();
	}
	if(j.contains("outpath"))
	{
		outpath = fs::u8path(j.at("outpath").get<std::string>());
		rate = j.at("tbrate").get<std::string>();
		ratelim_unit = j.at("com_rate");
		cbtime = j.at("cbtime");
		cbsubs = j.at("cbsubs");
		com_chap = j.at("com_chap");
		cbkeyframes = j.at("cbkeyframes");
		cbthumb = j.at("cbthumb");
		mode = j.value("output_mode", j.value("cbmp3", false) ? output_mode::mp3 : output_mode::video);
		max_height = j.value("max_height", 0u);
		save_subs = j.value("save_subs", false);
		cbargs = j.at("cbargs");
		argset = j.at("com_args").get<std::string>();
		progtext = j.at("progtext").get<std::string>();
		progval = j.at("progval");
		prog_amount = j.at("prog_amount");
		progval_shadow = j.at("progval_shadow");
	}
}


void GUI::gui_bottom::to_json(nlohmann::json &j, bool include_output)
{
	using namespace nana;
	if(!playlist_source.url.empty())
		j["playlist_source"] = {{"url", to_utf8(playlist_source.url)}, {"position", playlist_source.position}};
	if(!vidinfo.empty())
		j["vidinfo"] = vidinfo;
	if(!playlist_info.empty())
		j["playlist_info"] = playlist_info;
	if(!strfmt.empty())
	{
		j["strfmt"] = to_utf8(strfmt);
		j["use_strfmt"] = use_strfmt;
	}
	if(!fmt1.empty())
		j["fmt1"] = to_utf8(fmt1);
	if(!fmt2.empty())
		j["fmt2"] = to_utf8(fmt2);
	if(!cmdinfo.empty())
		j["cmdinfo"] = to_utf8(cmdinfo);
	if(!playlist_vid_cmdinfo.empty())
		j["playlist_vid_cmdinfo"] = to_utf8(playlist_vid_cmdinfo);
	if(!playsel_string.empty())
		j["playsel_string"] = to_utf8(playsel_string);
	if(idx_error)
		j["idx_error"] = idx_error;
	if(is_yttab)
		j["is_yttab"] = true;
	if(is_ytplaylist)
		j["is_ytplaylist"] = true;
	if(is_gen_playlist)
		j["is_gen_playlist"] = is_gen_playlist;
	if(include_output)
	{
		if(!pgui->outbox.buffer(url).empty())
			j["output_buffer"] = pgui->outbox.buffer(url);
		if(pgui->outbox.commands.contains(url))
			j["dlcmd"] = pgui->outbox.commands[url];
	}
	if(!outfile.empty())
		j["outfile"] = to_utf8(outfile.wstring());
	if(!media_title.empty())
		j["media_title"] = media_title;
	if(!sub_format.empty())
		j["sub_format"] = sub_format;
	if(!sub_langs.empty())
		j["sub_langs"] = sub_langs;

	j["outpath"] = to_utf8(outpath.wstring());
	j["tbrate"] = rate;
	j["com_rate"] = ratelim_unit;
	j["cbtime"] = cbtime;
	j["cbsubs"] = cbsubs;
	j["com_chap"] = com_chap;
	j["cbkeyframes"] = cbkeyframes;
	j["cbthumb"] = cbthumb;
	j["output_mode"] = mode;
	j["max_height"] = max_height;
	j["save_subs"] = save_subs;
	j["cbargs"] = cbargs;
	j["com_args"] = argset;
	j["progtext"] = include_output ? progtext : std::string{};
	j["progval"] = include_output ? progval : 0;
	j["prog_amount"] = include_output ? prog_amount : 0;
	j["progval_shadow"] = include_output ? progval_shadow : 0;
}
