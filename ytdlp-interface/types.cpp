#include "types.hpp"
#include "util.hpp"
#include "gui.hpp"


std::string version_t::string()
{
	auto fmt = [](int i)
	{
		auto str {std::to_string(i)};
		return str.size() == 1 ? '0' + str : str;
	};
	return std::to_string(year) + '.' + fmt(month) + '.' + fmt(day);
}


bool version_t::operator > (const version_t &o)
{
	auto self {std::chrono::days{day} + std::chrono::months{month} + std::chrono::years{year}};
	auto other {std::chrono::days{o.day} + std::chrono::months{o.month} + std::chrono::years{o.year}};
	return self > other;
}


bool version_t::operator == (const version_t &o)
{
	auto self {std::chrono::days{day} + std::chrono::months{month} + std::chrono::years{year}};
	auto other {std::chrono::days{o.day} + std::chrono::months{o.month} + std::chrono::years{o.year}};
	return self == other;
}


bool version_t::operator != (const version_t &o)
{
	auto self {std::chrono::days{day} + std::chrono::months{month} + std::chrono::years{year}};
	auto other {std::chrono::days{o.day} + std::chrono::months{o.month} + std::chrono::years{o.year}};
	return self != other;
}


semver_t::semver_t(std::string ver_tag)
{
	if(!ver_tag.empty())
	{
		std::string strmajor, strminor, strpatch;
		if(ver_tag[0] == 'v')
			ver_tag.erase(0, 1);
		auto pos {ver_tag.find('.')};
		if(pos != -1)
		{
			strmajor = ver_tag.substr(0, pos++);
			auto pos2 {ver_tag.find('.', pos)};
			if(pos2 != -1)
			{
				strminor = ver_tag.substr(pos, pos2++ - pos);
				strpatch = ver_tag.substr(pos2);
			}
		}

		try
		{
			major = std::stoi(strmajor);
			minor = std::stoi(strminor);
			patch = std::stoi(strpatch);
		}
		catch(...) {}
	}
}


std::string semver_t::string() const noexcept
{
	using namespace std;
	return to_string(major) + '.' + to_string(minor) + '.' + to_string(patch);
}


bool semver_t::operator > (const semver_t &o)
{
	return major > o.major || major == o.major && minor > o.minor || major == o.major && minor == o.minor && patch > o.patch;
}


bool semver_t::operator < (const semver_t &o)
{
	return major < o.major || major == o.major && minor < o.minor || major == o.major && minor == o.minor && patch < o.patch;
}


bool semver_t::operator == (const semver_t &o)
{
	return major == o.major && minor == o.minor && patch == o.patch;
}


bool semver_t::operator!=(const semver_t &o)
{
	return major != o.major || minor != o.minor || patch != o.patch;
}


void theme_t::make_default(bool dark)
{
	using namespace nana;

	if(dark)
	{
		nimbus = color {"#82efbf"};
		fmbg_raw = color {"#0d121c"};
		tbfg = lbfg  = color {"#f1f5fc"};
		btn_bg_raw = color {"#1b2737"};
		Label_fg = btn_fg = cbox_fg = color {"#e2eaf5"};
		Text_fg = color {"#def"};
		Text_fg_error = color {"#f99"};
		path_fg = colors::white;
		sep_bg = color {"#777"};
		expcol_fg = color {"#999"};
		gpfg = "0x65EFA6";
		gpfg_clr = color {"#65efa6"};
		lb_headerbg_raw = color {"#182434"};
		title_fg = nana::color {"#82efbf"};
		path_link_fg = color {"#65efa6"};
		tbkw = color {"#b5c5d5"};
		tbkw_id = color {"#ccc"};
		tbkw_special = color {"#F0B0A0"};
		tbkw_warning = color {"#EEBF00"};
		tbkw_error = color {"#CA86E3"};
		overlay_fg = border = color {"#666"};
		tb_selbg = color {"#255744"};
		tree_selbg = color {"#354F5C"};
		tree_selfg = color {"#569EBD"};
		tree_hilitebg = color {"#28353D"};
		tree_hilitefg = color {"#48606A"};
		tree_parent_node = color {"#ddd"};
		tree_expander = colors::white;
		tree_expander_hovered = color {"#ade"};
		tree_key_fg = color {"#ebebe3"};
		tree_val_fg = color {"#d8e8ff"};
		list_check_highlight_fg = color {"#bbb"};
		list_check_highlight_bg = color {"#6D4941"};
		msg_label_fg = Label_fg;
		lbselfg = color {"#e5fff1"};
		lbselbg = color {"#1c5343"};
		lbhilite = color {"#24354a"};
		contrast(shade, true);
	}
	else
	{
		// Warm workstation grey, dark ink and green selection on a paper-like list.
		nimbus = color {"#006345"};
		fmbg_raw = color {"#dddcd2"};
		btn_bg_raw = color {"#e9e9df"};
		lb_headerbg_raw = color {"#cccec2"};
		tbfg = lbfg = color {"#101d23"};
		Label_fg = btn_fg = cbox_fg = msg_label_fg = color {"#132329"};
		Text_fg = path_fg = color {"#143425"};
		Text_fg_error = tbkw_error = color {"#971e35"};
		path_link_fg = title_fg = tbkw = color {"#004c32"};
		sep_bg = border = color {"#54635e"};
		expcol_fg = overlay_fg = tbkw_id = color {"#354c48"};
		gpfg = "0x0C4939";
		gpfg_clr = color {"#0c4939"};
		tbkw_special = color {"#513693"};
		tbkw_warning = color {"#864400"};
		tb_selbg = color {"#00593b"};
		tree_selbg = lbselbg = color {"#abe1b5"};
		tree_selfg = lbselfg = color {"#003e29"};
		tree_hilitebg = lbhilite = color {"#d7e5d0"};
		tree_hilitefg = tree_parent_node = tree_expander = color {"#132a28"};
		tree_expander_hovered = tree_val_fg = color {"#004c32"};
		tree_key_fg = color {"#173e64"};
		list_check_highlight_fg = color {"#502c17"};
		list_check_highlight_bg = color {"#ffddbd"};
		contrast(shade, false);
	}
}


void theme_t::contrast(double factor, bool dark)
{
	using namespace nana;
	shade = std::clamp(factor, .0, .3);
	if(dark)
	{
		fmbg = fmbg_raw.blend(colors::black, shade);
		lbbg = fmbg.blend(colors::black, .035);
		gpbg = tree_bg = fmbg.blend(colors::white, .035);
		btn_bg = btn_bg_raw.blend(colors::black, shade);
		lb_headerbg = lb_headerbg_raw.blend(colors::black, shade);
		tb_selbg_unfocused = tb_selbg.blend(colors::black, .3);
		tree_selhilitebg = tree_selbg.blend(colors::white, .06);
		tree_selhilitefg = tree_selfg.blend(colors::white, .2);
	}
	else
	{
		const double strength = shade / .3;
		const color slate {"#3e504b"};
		fmbg = fmbg_raw.blend(slate, .12 * strength);
		lbbg = fmbg_raw.blend(colors::white, .42 + .33 * strength);
		tree_bg = gpbg = fmbg_raw.blend(slate, .08 + .14 * strength);
		btn_bg = btn_bg_raw.blend(slate, .18 * strength);
		lb_headerbg = lb_headerbg_raw.blend(slate, .23 * strength);
		tb_selbg_unfocused = tb_selbg.blend(slate, .45);
		tree_selhilitebg = tree_selbg.blend(slate, .12);
		tree_selhilitefg = tree_selfg;
	}
}


namespace nana
{
	void to_json(nlohmann::json &j, const color &clr)
	{
		j = clr.rgba().value >> 8;
	}

	void from_json(const nlohmann::json &j, color &clr)
	{
		clr = static_cast<color_rgb>(j.get<unsigned>());
	}
}


void theme_t::to_json(nlohmann::json &j) const
{
	j["nimbus"] = nimbus;
	j["fmbg_raw"] = fmbg_raw;
	j["tbfg"] = tbfg;
	j["btn_bg_raw"] = btn_bg_raw;
	j["Label_fg"] = Label_fg;
	j["btn_fg"] = btn_fg;
	j["cbox_fg"] = cbox_fg;
	j["Text_fg"] = Text_fg;
	j["Text_fg_error"] = Text_fg_error;
	j["path_fg"] = path_fg;
	j["sep_bg"] = sep_bg;
	j["expcol_fg"] = expcol_fg;
	j["gpfg"] = gpfg;
	j["lb_headerbg_raw"] = lb_headerbg_raw;
	j["title_fg"] = title_fg;
	j["path_link_fg"] = path_link_fg;
	j["tbkw"] = tbkw;
	j["tbkw_id"] = tbkw_id;
	j["tbkw_special"] = tbkw_special;
	j["tbkw_warning"] = tbkw_warning;
	j["tbkw_error"] = tbkw_error;
	j["overlay_fg"] = overlay_fg;
	j["border"] = border;
	j["tb_selbg"] = tb_selbg;
	j["tree_selbg"] = tree_selbg;
	j["tree_selfg"] = tree_selfg;
	j["tree_hilitebg"] = tree_hilitebg;
	j["tree_hilitefg"] = tree_hilitefg;
	j["tree_selhilitebg"] = tree_selhilitebg;
	j["tree_selhilitefg"] = tree_selhilitefg;
	j["tree_parent_node"] = tree_parent_node;
	j["tree_expander"] = tree_expander;
	j["tree_expander_hovered"] = tree_expander_hovered;
	j["tree_key_fg"] = tree_key_fg;
	j["tree_val_fg"] = tree_val_fg;
	j["list_check_highlight_fg"] = list_check_highlight_fg;
	j["list_check_highlight_bg"] = list_check_highlight_bg;
	j["msg_label_fg"] = msg_label_fg;
	j["lbselbg"] = lbselbg;
	j["lbselfg"] = lbselfg;
	j["lbhilite"] = lbhilite;
	j["lbfg"] = lbfg;
}


void theme_t::from_json(const nlohmann::json &j)
{
	nimbus = j.at("nimbus");
	fmbg_raw = j.at("fmbg_raw");
	tbfg = j.at("tbfg");
	btn_bg_raw = j.at("btn_bg_raw");
	Label_fg = j.at("Label_fg");
	btn_fg = j.at("btn_fg");
	cbox_fg = j.at("cbox_fg");
	Text_fg = j.at("Text_fg");
	Text_fg_error = j.at("Text_fg_error");
	path_fg = j.at("path_fg");
	sep_bg = j.at("sep_bg");
	expcol_fg = j.at("expcol_fg");
	gpfg = j.at("gpfg");
	lb_headerbg_raw = j.at("lb_headerbg_raw");
	title_fg = j.at("title_fg");
	path_link_fg = j.at("path_link_fg");
	tbkw = j.at("tbkw");
	tbkw_id = j.at("tbkw_id");
	tbkw_special = j.at("tbkw_special");
	tbkw_warning = j.at("tbkw_warning");
	tbkw_error = j.at("tbkw_error");
	overlay_fg = j.at("overlay_fg");
	border = j.at("border");
	tb_selbg = j.at("tb_selbg");
	tree_selbg = j.at("tree_selbg");
	tree_selfg = j.at("tree_selfg");
	tree_hilitebg = j.at("tree_hilitebg");
	tree_hilitefg = j.at("tree_hilitefg");
	tree_selhilitebg = j.at("tree_selhilitebg");
	tree_selhilitefg = j.at("tree_selhilitefg");
	tree_parent_node = j.at("tree_parent_node");
	tree_expander = j.at("tree_expander");
	tree_expander_hovered = j.at("tree_expander_hovered");
	tree_key_fg = j.at("tree_key_fg");
	tree_val_fg = j.at("tree_val_fg");
	list_check_highlight_fg = j.at("list_check_highlight_fg");
	list_check_highlight_bg = j.at("list_check_highlight_bg");
	msg_label_fg = j.at("msg_label_fg");
	lbselbg = j.at("lbselbg");
	lbselfg = j.at("lbselfg");
	lbhilite = j.at("lbhilite");
	lbfg = j.at("lbfg");
}


void settings_t::to_jpreset(nlohmann::json &j) const
{
	using namespace nana;
	if(!j.empty())
		j.clear();
	j["outpath"] = outpath;
	j["fmt1"] = to_utf8(fmt1);
	j["fmt2"] = to_utf8(fmt2);
	j["ratelim"] = ratelim;
	j["ratelim_unit"] = ratelim_unit;
	j["cbsubs"] = cbsubs;
	j["cbthumb"] = cbthumb;
	j["cbtime"] = cbtime;
	j["cbkeyframes"] = cbkeyframes;
	j["output_mode"] = mode;
	j["pref_res"] = pref_res;
	j["pref_video"] = pref_video;
	j["pref_audio"] = pref_audio;
	j["pref_fps"] = pref_fps;
	j["cbargs"] = cbargs;
	if(argsets.empty())
		j["argsets"] = nlohmann::json::array();
	else for(auto &el : argsets)
		j["argsets"].push_back(el);
	j["output_template"] = to_utf8(output_template);
	j["max_concurrent_downloads"] = max_concurrent_downloads;
	j["cb_lengthyproc"] = cb_lengthyproc;
	j["max_proc_dur"] = max_proc_dur.count();
	if(outpaths.empty())
		j["outpaths"] = nlohmann::json::array();
	else for(auto &path : outpaths)
		j["outpaths"].push_back(to_utf8(path));
	j["common_dl_options"] = common_dl_options;
	j["open_dialog_origin"] = open_dialog_origin;
	j["playlist_indexing"] = to_utf8(playlist_indexing);
	j["cb_zeropadding"] = cb_zeropadding;
	j["cb_playlist_folder"] = cb_playlist_folder;
	j["output_template_bandcamp"] = to_utf8(output_template_bandcamp);
	j["json_hide_null"] = json_hide_null;
	j["audio_multistreams"] = audio_multistreams;
	for(auto i : sblock_mark)
		j["sblock"]["mark"].push_back(i);
	for(auto i : sblock_remove)
		j["sblock"]["remove"].push_back(i);
	j["sblock"]["cb_mark"] = cb_sblock_mark;
	j["sblock"]["cb_remove"] = cb_sblock_remove;
	j["proxy"]["enabled"] = cb_proxy;
	j["proxy"]["URL"] = to_utf8(proxy);
	j["pref_vcodec"] = pref_vcodec;
	j["pref_acodec"] = pref_acodec;
	j["argset"] = argset;
	j["cb_premium"] = cb_premium;
	j["cb_save_errors"] = cb_save_errors;
	j["cb_clear_done"] = cb_clear_done;
	j["cb_add_on_focus"] = cb_add_on_focus;
	j["com_chap"] = com_chap;
	j["com_cookies"] = com_cookies;
	j["max_data_threads"] = max_data_threads;
	j["cookie_options"] = to_utf8(cookie_options);
	j["cb_display_custom_filenames"] = cb_display_custom_filenames;
	j["cb_aria"] = cb_aria;
	j["aria_options"] = aria_options;
}


void settings_t::from_jpreset(const nlohmann::json &j)
{
	using nana::to_wstring;
	outpath = j.at("outpath").get<std::string>();
	fmt1 = to_wstring(j.at("fmt1").get<std::string>());
	fmt2 = to_wstring(j.at("fmt2").get<std::string>());
	ratelim = j.at("ratelim");
	ratelim_unit = j.at("ratelim_unit");
	cbsubs = j.at("cbsubs");
	cbthumb = j.at("cbthumb");
	cbtime = j.at("cbtime");
	cbkeyframes = j.at("cbkeyframes");
	mode = j.value("output_mode", j.value("cbmp3", false) ? output_mode::mp3 : output_mode::video);
	pref_res = j.at("pref_res");
	pref_video = j.at("pref_video");
	pref_audio = j.at("pref_audio");
	pref_fps = j.at("pref_fps");
	cbargs = j.at("cbargs");
	for(auto &el : j.at("argsets"))
		argsets.push_back(el.get<std::string>());
	output_template = to_wstring(j.at("output_template").get<std::string>());
	max_concurrent_downloads = j.at("max_concurrent_downloads");
	cb_lengthyproc = j.at("cb_lengthyproc");
	max_proc_dur = std::chrono::milliseconds {j.at("max_proc_dur").get<int>()};
	if(j.contains("outpaths"))
		for(auto &el : j.at("outpaths"))
			outpaths.insert(to_wstring(el.get<std::string>()));
	common_dl_options = j.at("common_dl_options");
	open_dialog_origin = j.at("open_dialog_origin");
	playlist_indexing = to_wstring(j.at("playlist_indexing").get<std::string>());
	cb_zeropadding = j.at("cb_zeropadding");
	cb_playlist_folder = j.at("cb_playlist_folder");
	output_template_bandcamp = to_wstring(j.at("output_template_bandcamp").get<std::string>());
	json_hide_null = j.at("json_hide_null");
	audio_multistreams = j.at("audio_multistreams");
	const auto &jblock {j.at("sblock")};
	if(jblock.contains("mark"))
		for(auto &el : jblock.at("mark"))
			sblock_mark.push_back(el.get<int>());
	if(jblock.contains("remove"))
		for(auto &el : jblock.at("remove"))
			sblock_remove.push_back(el.get<int>());
	cb_sblock_mark = j.at("sblock").at("cb_mark");
	cb_sblock_remove = j.at("sblock").at("cb_remove");
	cb_proxy = j.at("proxy").at("enabled");
	proxy = to_wstring(j.at("proxy").at("URL").get<std::string>());
	pref_vcodec = j.at("pref_vcodec");
	pref_acodec = j.at("pref_acodec");
	argset = j.at("argset");
	cb_premium = j.at("cb_premium");
	cb_save_errors = j.at("cb_save_errors");
	cb_clear_done = j.at("cb_clear_done");
	cb_add_on_focus = j.at("cb_add_on_focus");
	com_chap = j.at("com_chap");
	com_cookies = j.at("com_cookies");
	max_data_threads = j.at("max_data_threads");
	cookie_options = j.at("cookie_options").get<std::string>();
	/*if(j.contains("cb_aria")); // inexplicably fails (returns true when key "cb_aria" doesn't exist)
	{
		cb_aria = j.at("cb_aria");
		aria_options = j.at("aria_options").get<std::string>();
	}*/
	try
	{
		cb_aria = j.at("cb_aria");
		aria_options = j.at("aria_options").get<std::string>();
	}
	catch(const nlohmann::json::out_of_range) {}
	try
	{
		cb_cookies = j.at("cb_cookies");
		cookies_path = j.at("cookies_path").get<std::string>();
	}
	catch(const nlohmann::json::out_of_range) {}
	if(jblock.contains("cb_display_custom_filenames"))
		cb_display_custom_filenames = j.at("cb_display_custom_filenames");
}


void settings_t::from_preset(const settings_t &p)
{
	outpath = p.outpath;
	fmt1 = p.fmt1;
	fmt2 = p.fmt2;
	ratelim = p.ratelim;
	ratelim_unit = p.ratelim_unit;
	cbsubs = p.cbsubs;
	cbthumb = p.cbthumb;
	cbtime = p.cbtime;
	cbkeyframes = p.cbkeyframes;
	mode = p.mode;
	pref_res = p.pref_res;
	pref_video = p.pref_video;
	pref_audio = p.pref_audio;
	pref_fps = p.pref_fps;
	cbargs = p.cbargs;
	argsets = p.argsets;
	output_template = p.output_template;
	max_concurrent_downloads = p.max_concurrent_downloads;
	cb_lengthyproc = p.cb_lengthyproc;
	max_proc_dur = p.max_proc_dur;
	outpaths = p.outpaths;
	common_dl_options = p.common_dl_options;
	open_dialog_origin = p.open_dialog_origin;
	playlist_indexing = p.playlist_indexing;
	cb_zeropadding = p.cb_zeropadding;
	cb_playlist_folder = p.cb_playlist_folder;
	output_template_bandcamp = p.output_template_bandcamp;
	json_hide_null = p.json_hide_null;
	audio_multistreams = p.audio_multistreams;
	sblock_mark = p.sblock_mark;
	sblock_remove = p.sblock_remove;
	cb_sblock_mark = p.cb_sblock_mark;
	cb_sblock_remove = p.cb_sblock_remove;
	cb_proxy = p.cb_proxy;
	proxy = p.proxy;
	pref_vcodec = p.pref_vcodec;
	pref_acodec = p.pref_acodec;
	argset = p.argset;
	cb_premium = p.cb_premium;
	cb_save_errors = p.cb_save_errors;
	cb_clear_done = p.cb_clear_done;
	cb_add_on_focus = p.cb_add_on_focus;
	com_chap = p.com_chap;
	com_cookies = p.com_cookies;
	max_data_threads = p.max_data_threads;
	cookie_options = p.cookie_options;
	cb_display_custom_filenames = p.cb_display_custom_filenames;
	cb_aria = p.cb_aria;
	aria_options = p.aria_options;
	cb_cookies = p.cb_cookies;
	cookies_path = p.cookies_path;
}


bool settings_t::equals_preset(const settings_t &p)
{
	return 
		outpath == p.outpath &&
		fmt1 == p.fmt1 &&
		fmt2 == p.fmt2 &&
		ratelim == p.ratelim &&
		ratelim_unit == p.ratelim_unit &&
		cbsubs == p.cbsubs &&
		cbthumb == p.cbthumb &&
		cbtime == p.cbtime &&
		cbkeyframes == p.cbkeyframes &&
		mode == p.mode &&
		pref_res == p.pref_res &&
		pref_video == p.pref_video &&
		pref_audio == p.pref_audio &&
		pref_fps == p.pref_fps &&
		cbargs == p.cbargs &&
		argsets == p.argsets &&
		output_template == p.output_template &&
		max_concurrent_downloads == p.max_concurrent_downloads &&
		cb_lengthyproc == p.cb_lengthyproc &&
		max_proc_dur == p.max_proc_dur &&
		outpaths == p.outpaths &&
		common_dl_options == p.common_dl_options &&
		open_dialog_origin == p.open_dialog_origin &&
		playlist_indexing == p.playlist_indexing &&
		cb_zeropadding == p.cb_zeropadding &&
		cb_playlist_folder == p.cb_playlist_folder &&
		output_template_bandcamp == p.output_template_bandcamp &&
		json_hide_null == p.json_hide_null &&
		audio_multistreams == p.audio_multistreams &&
		sblock_mark == p.sblock_mark &&
		sblock_remove == p.sblock_remove &&
		cb_sblock_mark == p.cb_sblock_mark &&
		cb_sblock_remove == p.cb_sblock_remove &&
		cb_proxy == p.cb_proxy &&
		proxy == p.proxy &&
		pref_vcodec == p.pref_vcodec &&
		pref_acodec == p.pref_acodec &&
		argset == p.argset &&
		cb_premium == p.cb_premium &&
		cb_save_errors == p.cb_save_errors &&
		cb_clear_done == p.cb_clear_done &&
		cb_add_on_focus == p.cb_add_on_focus &&
		com_chap == p.com_chap &&
		com_cookies == p.com_cookies &&
		max_data_threads == p.max_data_threads &&
		cb_display_custom_filenames == p.cb_display_custom_filenames &&
		cb_aria == p.cb_aria &&
		aria_options == p.aria_options &&
		cookie_options == p.cookie_options &&
		cb_cookies == p.cb_cookies &&
		cookies_path == p.cookies_path;
}


void settings_t::to_json(nlohmann::json &j) const
{
	using nana::to_utf8;

	j["cb_custom_dark_theme"] = cb_custom_dark_theme;
	j["cb_custom_light_theme"] = cb_custom_light_theme;
	theme_dark.to_json(j["theme"]["dark"]);
	theme_light.to_json(j["theme"]["light"]);

	auto &jitems {j["unfinished_queue_items"] = nlohmann::json::array()};

	for(const auto &el : unfinished_queue_items)
	{
		if(el.first.empty())
			for(const auto &url : el.second)
				jitems.push_back(url);
		else if(!el.second.empty())
		{
			jitems.push_back(nlohmann::json::object());
			auto &jobj {jitems.back()};
			jobj["name"] = el.first;
			auto &jcat {jobj["items"] = nlohmann::json::array()};
			for(const auto &url : el.second)
				jcat.push_back(url);
		}
	}

	auto &jpresets {j["presets"] = nlohmann::json::array()};
	for(const auto &el : GUI::conf_presets)
	{
		jpresets.push_back(nlohmann::json::object());
		auto &jpreset {jpresets.back()};
		jpreset["name"] = el.first;
		el.second.to_jpreset(jpreset["data"]);
	}

	j["com_cookies"] = com_cookies;
	j["ytdlp_path"] = ytdlp_path;
	j["outpath"] = outpath;
	j["fmt1"] = to_utf8(fmt1);
	j["fmt2"] = to_utf8(fmt2);
	j["ratelim"] = ratelim;
	j["com_chap"] = com_chap;
	j["ratelim_unit"] = ratelim_unit;
	j["cbsubs"] = cbsubs;
	j["cbthumb"] = cbthumb;
	j["cbtime"] = cbtime;
	j["cbkeyframes"] = cbkeyframes;
	j["output_mode"] = mode;
	j["pref_res"] = pref_res;
	j["pref_video"] = pref_video;
	j["pref_audio"] = pref_audio;
	j["pref_fps"] = pref_fps;
	j["cbtheme"] = cbtheme;
	j["contrast"] = contrast;
	j["cbargs"] = cbargs;
	j["kwhilite"] = kwhilite;
	j["argsets"] = argsets;
	j["output_template"] = to_utf8(output_template);
	j["max_concurrent_downloads"] = max_concurrent_downloads;
	j["cb_lengthyproc"] = cb_lengthyproc;
	j["max_proc_dur"] = max_proc_dur.count();
	j["common_dl_options"] = common_dl_options;
	j["gpopt_hidden"] = gpopt_hidden;
	j["group_by_folder"] = group_by_folder;
	j["open_dialog_origin"] = open_dialog_origin;
	j["playlist_indexing"] = to_utf8(playlist_indexing);
	j["cb_zeropadding"] = cb_zeropadding;
	j["cb_playlist_folder"] = cb_playlist_folder;
	j["window"]["x"] = winrect.x;
	j["window"]["y"] = winrect.y;
	j["window"]["w"] = winrect.width;
	j["window"]["h"] = winrect.height;
	j["window"]["zoomed"] = zoomed;
	j["window"]["dpi"] = nana::api::screen_dpi(true);
	for(auto &path : outpaths)
		j["outpaths"].push_back(to_utf8(path));
	j["queue_columns"]["eta"] = col_eta;
	j["queue_columns"]["format"] = col_format;
	j["queue_columns"]["format_note"] = col_format_note;
	j["queue_columns"]["ext"] = col_ext;
	j["queue_columns"]["fsize"] = col_fsize;
	j["queue_columns"]["website_icon"] = col_site_icon;
	j["queue_columns"]["website_text"] = col_site_text;
	j["output_template_bandcamp"] = to_utf8(output_template_bandcamp);
	j["json_hide_null"] = json_hide_null;
	j["ytdlp_nightly"] = ytdlp_nightly;
	j["check_yt_dlp_on_startup"] = check_yt_dlp_on_startup;
	j["audio_multistreams"] = audio_multistreams;
	j["cbsnap"] = cbsnap;
	j["limit_output_buffer"] = limit_output_buffer;
	j["output_buffer_size"] = output_buffer_size;
	j["pref_vcodec"] = pref_vcodec;
	j["pref_acodec"] = pref_acodec;
	j["argset"] = argset;
	j["cb_premium"] = cb_premium;
	j["cbminw"] = cbminw;
	j["cb_save_errors"] = cb_save_errors;
	j["cb_ffplay"] = cb_ffplay;
	j["ffmpeg_path"] = ffmpeg_path;
	j["cb_clear_done"] = cb_clear_done;
	j["cb_formats_fsize_bytes"] = cb_formats_fsize_bytes;
	j["cb_add_on_focus"] = cb_add_on_focus;
	j["max_data_threads"] = max_data_threads;
	j["cookie_options"] = cookie_options;
	j["cb_aria"] = cb_aria;
	j["aria_options"] = aria_options;
	j["sub_format"] = sub_format;
	j["sub_langs"] = sub_langs;
	j["ui_language"] = polish_ui ? "pl" : "en";
	j["subtitle_filter"] = subtitle_filter;

	for(auto i : sblock_mark)
		j["sblock"]["mark"].push_back(i);
	for(auto i : sblock_remove)
		j["sblock"]["remove"].push_back(i);

	j["sblock"]["cb_mark"] = cb_sblock_mark;
	j["sblock"]["cb_remove"] = cb_sblock_remove;
	j["proxy"]["enabled"] = cb_proxy;
	j["proxy"]["URL"] = to_utf8(proxy);
	j["cb_display_custom_filenames"] = cb_display_custom_filenames;
	j["cb_cookies"] = cb_cookies;
	j["cookies_path"] = cookies_path;
}


void settings_t::from_json(const nlohmann::json &j)
{
	using nana::to_wstring;

	ytdlp_path = j.at("ytdlp_path").get<std::string>();
	if(!ytdlp_path.empty())
		ytdlp_path = util::to_relative_path(ytdlp_path);
	if(ytdlp_path.empty() || !fs::exists(ytdlp_path))
	{
		auto appdir {util::appdir()};
		if(fs::exists(appdir / "ytdl-patched-red.exe"))
			ytdlp_path = ".\\ytdl-patched-red.exe";
		else if(fs::exists(appdir / ytdlp_fname))
			ytdlp_path = ".\\" + ytdlp_fname;
	}
	outpath = util::to_relative_path(j.at("outpath").get<std::string>());
	fmt1 = to_wstring(j.at("fmt1").get<std::string>());
	fmt2 = to_wstring(j.at("fmt2").get<std::string>());
	ratelim = j.at("ratelim");
	ratelim_unit = j.at("ratelim_unit");
	if(j.contains("cbkeyframes")) // v1.1
	{
		cbsubs = j.at("cbsubs");
		cbthumb = j.at("cbthumb");
		cbtime = j.at("cbtime");
		cbkeyframes = j.at("cbkeyframes");
		mode = j.value("output_mode", j.value("cbmp3", false) ? output_mode::mp3 : output_mode::video);
	}
	if(j.contains("pref_res")) // v1.2
	{
		if(!j.contains("json_hide_null")) // v2.2 added two options at the top
			pref_res = j.at("pref_res").get<unsigned>() + 2;
		else pref_res = j.at("pref_res");
		pref_video = j.at("pref_video");
		pref_audio = j.at("pref_audio");
		pref_fps = j.at("pref_fps");
	}
	if(j.contains("cbtheme")) // v1.3
		cbtheme = j.at("cbtheme");
	if(j.contains("contrast")) // v1.4
	{
		contrast = j.at("contrast");
		cbargs = j.at("cbargs");
		if(j.contains("args"))
		{
			argsets.push_back(j.at("args").get<std::string>());
		}
	}
	if(j.contains("kwhilite")) // v1.5
	{
		kwhilite = j.at("kwhilite");
		for(auto &el : j.at("argsets"))
			argsets.push_back(el.get<std::string>());
	}
	if(j.contains("output_template")) // v1.6
	{
		output_template = to_wstring(j.at("output_template").get<std::string>());
		max_concurrent_downloads = j.at("max_concurrent_downloads");
		cb_lengthyproc = j.at("cb_lengthyproc");
		max_proc_dur = std::chrono::milliseconds {j.at("max_proc_dur").get<int>()};
		if(!j.at("unfinished_queue_items").empty())
		{
			const auto cat0 {unfinished_queue_items.size()};
			unfinished_queue_items.emplace_back("", std::vector<std::string>{});
			for(auto &el : j.at("unfinished_queue_items"))
			{
				if(el.is_string())
					unfinished_queue_items[cat0].second.push_back(el);
				else if(el.is_object())
				{
					auto &cat {unfinished_queue_items.emplace_back(el["name"], std::vector<std::string>{}).second};
					for(auto &url : el["items"])
						cat.push_back(url);
				}
			}
		}
		if(j.contains("outpaths"))
			for(auto &el : j.at("outpaths"))
				outpaths.insert(to_wstring(el.get<std::string>()));
		common_dl_options = j.at("common_dl_options");
	}
	else
	{
		output_template = output_template_default;
		outpaths.insert(outpath);
	}
	group_by_folder = j.value("group_by_folder", false);
	if(j.contains("open_dialog_origin")) // v1.7
	{
		gpopt_hidden = j.at("gpopt_hidden");
		open_dialog_origin = j.at("open_dialog_origin");
		playlist_indexing = to_wstring(j.at("playlist_indexing").get<std::string>());
	}
	if(j.contains("cb_zeropadding")) // v1.8
	{
		cb_zeropadding = j.at("cb_zeropadding");
		cb_playlist_folder = j.at("cb_playlist_folder");
		winrect.x = j.at("window").at("x");
		winrect.y = j.at("window").at("y");
		winrect.width = j.at("window").at("w");
		winrect.height = j.at("window").at("h");
		zoomed = j.at("window").at("zoomed");
		if(j.at("window").contains("dpi"))
			dpi = j.at("window").at("dpi");
		else dpi = nana::api::screen_dpi(true);
	}
	if(j.contains("queue_columns") && j.at("queue_columns").contains("format"))
	{
		col_format = j.at("queue_columns").at("format");
		col_format_note = j.at("queue_columns").at("format_note");
		col_ext = j.at("queue_columns").at("ext");
		col_fsize = j.at("queue_columns").at("fsize");
	}
	if(j.contains("output_template_bandcamp")) // v2.1
	{
		output_template_bandcamp = to_wstring(j.at("output_template_bandcamp").get<std::string>());
	}
	if(j.contains("json_hide_null")) // v2.2
	{
		json_hide_null = j.at("json_hide_null");
	}
	polish_ui = j.contains("ui_language") && j.at("ui_language") == "pl";
	subtitle_filter = j.value("subtitle_filter", std::string{});
	check_yt_dlp_on_startup = j.value("check_yt_dlp_on_startup", true);
	if(j.contains("ytdlp_nightly")) // v2.3
	{
		col_site_icon = j.at("queue_columns").at("website_icon");
		col_site_text = j.at("queue_columns").at("website_text");
		ytdlp_nightly = j.at("ytdlp_nightly");
		audio_multistreams = j.at("audio_multistreams");
	}
	if(j.contains("sblock")) // v2.4
	{
		const auto &jblock {j.at("sblock")};
		if(jblock.contains("mark"))
			for(auto &el : jblock.at("mark"))
				sblock_mark.push_back(el.get<int>());
		if(jblock.contains("remove"))
			for(auto &el : jblock.at("remove"))
				sblock_remove.push_back(el.get<int>());
		cb_sblock_mark = j.at("sblock").at("cb_mark");
		cb_sblock_remove = j.at("sblock").at("cb_remove");
		cb_proxy = j.at("proxy").at("enabled");
		proxy = to_wstring(j.at("proxy").at("URL").get<std::string>());
	}
	if(j.contains("cbsnap")) // v2.5
	{
		cbsnap = j.at("cbsnap");
	}
	if(j.contains("limit_output_buffer")) // v2.6
	{
		limit_output_buffer = j.at("limit_output_buffer");
		output_buffer_size = j.at("output_buffer_size");
	}
	if(j.contains("pref_vcodec"))
	{
		pref_vcodec = j.at("pref_vcodec");
		pref_acodec = j.at("pref_acodec");
		argset = j.at("argset");
	}
	if(j.contains("cb_premium")) // v2.8
	{
		cb_premium = j.at("cb_premium");
		cbminw = j.at("cbminw");
		cb_save_errors = j.at("cb_save_errors");
		cb_ffplay = j.at("cb_ffplay");
	}
	if(j.contains("ffmpeg_path")) // v2.9
	{
		ffmpeg_path = j.at("ffmpeg_path").get<std::string>();
		if(!ffmpeg_path.empty())
			ffmpeg_path = util::to_relative_path(ffmpeg_path);
	}
	if(j.contains("cb_clear_done")) // v2.11
	{
		cb_clear_done = j.at("cb_clear_done");
		cb_formats_fsize_bytes = j.at("cb_formats_fsize_bytes");
		cb_add_on_focus = j.at("cb_add_on_focus");
	}
	if(j.contains("theme")) // v2.13
	{
		cb_custom_dark_theme = j.at("cb_custom_dark_theme");
		cb_custom_light_theme = j.at("cb_custom_light_theme");
		theme_dark.from_json(j.at("theme").at("dark"));
		theme_dark.contrast(contrast, true);
		theme_light.from_json(j.at("theme").at("light"));
		theme_light.contrast(contrast, false);
	}
	if(j.contains("com_chap")) // v2.13.3
	{
		com_chap = j.at("com_chap");
	}
	if(j.contains("com_cookies")) // v2.14
	{
		com_cookies = j.at("com_cookies");
	}
	if(j.contains("max_data_threads")) // v2.15
	{
		max_data_threads = j.at("max_data_threads");
		cookie_options = j.at("cookie_options").get<std::string>();
	}
	if(j.contains("presets")) // v2.16
	{
		for(auto &jpreset : j.at("presets"))
		{
			settings_t tempset;
			tempset.from_jpreset(jpreset.at("data"));
			GUI::conf_presets[jpreset.at("name")] = std::move(tempset);
		}
	}
	if(j.contains("cb_display_custom_filenames")) // v2.17
	{
		cb_display_custom_filenames = j.at("cb_display_custom_filenames");
	}
	if(j.contains("cb_aria")) // v2.18
	{
		cb_aria = j.at("cb_aria");
		aria_options = j.at("aria_options").get<std::string>();
		sub_format = j.at("sub_format").get<std::string>();
		sub_langs = j.at("sub_langs").get<std::string>();
		cb_cookies = j.at("cb_cookies");
		cookies_path = j.at("cookies_path").get<std::string>();
	}
	if(j.contains("queue_columns") && j.at("queue_columns").contains("eta"))
		col_eta = j.at("queue_columns").at("eta");
}
