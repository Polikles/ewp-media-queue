#pragma once

#include <thread>
#include <sstream>
#include <algorithm>
#include <unordered_set>
#include <iostream>
#include <atlbase.h> // CComPtr
#include <Shobjidl.h> // ITaskbarList3
#include <nana/gui/timer.hpp>
#include <optional>

#include "ui_language.hpp"
#include "widgets.hpp"
#include "themed_form.hpp"
#include "types.hpp"
#include "msgbox.hpp"
#include "util.hpp"
#include "queue_storage.hpp"
#include "queue_view.hpp"
#include "output_files.hpp"
#include "playlists.hpp"
#include "version.h"
#include "engine_update.hpp"
#include <future>

#undef min
#undef max

namespace fs = std::filesystem;
const int YTDLP_DOWNLOAD {0}, YTDLP_POSTPROCESS {1}, ADD_URL {2};
const bool X64 {INTPTR_MAX == INT64_MAX}, win7 {util::is_win7()};
const std::string ytdlp_fname {X64 ? (win7 ? "yt-dlp_win7.exe" : "yt-dlp.exe") : (win7 ? "yt-dlp_x86_win7.exe" : "yt-dlp_x86.exe")};


class GUI : public themed_form, IDropTarget
{
public:

	GUI();

	static settings_t conf;
	static std::unordered_map<std::string, settings_t> conf_presets;
	static nana::internationalization lang;
	fs::path confpath, infopath;
	std::function<bool()> fn_write_conf;
	queue_storage::store queue_store() const { return queue_storage::store {infopath.parent_path() / "unfinished_qitems"}; }
	bool items_initialized {false};

private:

	fs::path self_path, appdir;
	std::thread::id main_thread_id;
	// Optional for public FFmpeg and Deno metadata. Never part of saved settings.
	std::string session_github_token;
	engine::release deno_asset, ffmpeg_asset;
	std::string inet_error, url_latest_ffmpeg, url_latest_deno, url_latest_deno_relnotes;
	std::wstring drag_links, split_source;
	std::atomic_int active_info_threads {0}, total_info_threads {0}, loading_cached_items {0};
	std::atomic_bool save_queue {false}, queue_write_failed {false};
	bool queue_loaded {false}, queue_write_warning_shown {false}, run_active {false};
	std::wstringstream multiple_url_text;
	long minw {0}, minh {0}; // min frame size
	unsigned size_latest_ffmpeg {0}, size_latest_deno {0}, number_of_processors {4};
	bool thumbthr_working {false}, use_ffmpeg_location {false},
		lbq_can_drag {false},
		pwr_can_shutdown {false}, pwr_shutdown {false}, pwr_hibernate {false}, pwr_sleep {false}, start_suspend_fm {false}, 
		close_when_finished {false}, bot_showing {false};
	std::thread thr_versions, thr_ver_ffmpeg, thr_thumb, thr_releases_ffmpeg,
		thr_ver_deno, thr_releases_deno;
	CComPtr<ITaskbarList3> i_taskbar;
	UINT WM_TASKBAR_BUTTON_CREATED {0};
	const std::string ver_tag {"v" YTDLP_INTERFACE_VERSION}, title {"EwP Media Queue " + ver_tag};
	const unsigned MINW {900}, MINH {700}; // min client area size
	std::wstring last_selected;
	bool removing_items {false}, erasing_rows {false}, queue_menu_open {false};
	void clear_automatic_items();
	bool workers_stopped(const std::wstring &url);
	void erase_rows(const std::unordered_set<std::wstring> &requests);
	nana::timer tmsg, tqueue, t_load_qitem_data, t_url_flash;
	std::string tmsg_title, tmsg_text;
	nana::window tmsg_parent;

	struct { nana::menu *m {nullptr}; std::size_t pos {0}; } vidsel_item;

	const std::vector<std::wstring>
		com_res_options {L"none", L"4320", L"2160", L"1440", L"1080", L"720", L"480", L"360", L"240", L"144", l10n::tr(L"Best available")},
		com_audio_options {L"none", L"m4a", L"mp3", L"ogg", L"webm", L"flac", L"opus"},
		com_video_options {L"none", L"mp4", L"webm", L"mkv"},
		com_vcodec_options {L"none", L"av01", L"vp9.2", L"vp9", L"h265", L"h264", L"vp8", L"h263", L"theora"},
		com_acodec_options {L"none", L"flac", L"alac", L"wav", L"aiff", L"opus", L"vorbis", L"aac", L"mp4a", 
			L"mp3", L"ac4", L"eac3", L"ac3", L"dts"},
		sblock_cats_mark {L"all", L"sponsor", L"intro", L"outro", L"selfpromo", L"preview", L"filler", L"interaction", L"music_offtopic",
			L"poi_highlight", L"chapter", L"hook"},
		sblock_cats_remove {L"all", L"sponsor", L"intro", L"outro", L"selfpromo", L"preview", L"filler", L"interaction", L"music_offtopic", L"hook"},
		com_cookies_options {L"none", L"brave", L"chrome", L"chromium", L"edge", L"firefox", L"opera", L"safari", L"vivaldi", L"whale"};

	
	version_t ver_ffmpeg, ver_ffmpeg_latest;
	semver_t ver_deno, ver_deno_latest;

	static std::string height_name(unsigned value)
	{
		if(!value) return l10n::tr("Preferences");
		return value == best_available ? l10n::tr("Best available") : ::height_name(value);
	}

	inline static const std::vector<unsigned> heights {0, best_available, 2160, 1440, 1080, 720, 480, 360, 240, 144};
	const char *mode_names[8] {l10n::tr("Video"), l10n::tr("Audio (original first)"), l10n::tr("Audio (WAV)"), l10n::tr("Audio (MP3)"), l10n::tr("Subtitles only"),
		l10n::tr("Video + original audio"), l10n::tr("Video + WAV"), l10n::tr("Video + MP3")};
	const char *containers[3] {l10n::tr("Automatic"), "MP4", "MKV"};
	const char *qualities[3] {l10n::tr("High"), l10n::tr("Medium"), l10n::tr("Low")};
	struct batch_options
	{
		fs::path folder;
		output_mode mode;
		unsigned height;
		bool save_subs, embed;
		unsigned container, quality;
	};
	bool adding_links {false};
	std::wstring pending_review_links;
	class gui_bottom
	{
		GUI *pgui {nullptr};

	public:
		gui_bottom(GUI &gui);

		bool is_ytlink {false}, use_strfmt {false}, received_procmsg {false}, info_thread_active {false}, is_gen_playlist {false},
			is_ytplaylist {false}, is_ytchan {false}, is_bcplaylist {false}, is_bclink {false}, is_bcchan {false}, is_yttab {false},
			is_scplaylist {false}, cbtime {false}, cbthumb {false}, cbsubs {false}, cbkeyframes {false}, save_subs {false}, cbargs {false};
		output_mode mode {output_mode::video};
		unsigned max_height {0};
		unsigned container {1}, quality {0};
		// An empty preference inherits the configured default. A row can opt back into matching.
		static constexpr const char *match_audio = "@audio";
		const std::string &subtitle_languages() const
		{
			return sub_langs.empty() ? conf.sub_langs : sub_langs;
		}
		bool match_audio_language() const
		{
			const auto &langs = subtitle_languages();
			return langs.empty() || langs == match_audio;
		}
		bool audio_only() const
		{
			return mode == output_mode::original_audio || mode == output_mode::wav || mode == output_mode::mp3;
		}

		std::atomic<std::uint64_t> live_bytes {0};
		std::atomic_bool working {false}, graceful_exit {false}, working_info {true}, started {false}, queue_info_ready {false};
		std::atomic_bool finished {false};
		bool keep_completed {false}, pending_start {false}, succeeded {false}, released_slot {false};
		fs::path outpath, outfile;
		output_files::list outputs, received_outputs;
		std::string received_size, received_format;
		bool retain_result {};
		playlists::origin playlist_source;
		nlohmann::json vidinfo, playlist_info;
		std::vector<bool> playlist_selection;
		std::vector<std::pair<std::wstring, std::wstring>> sections;
		std::wstring url, strfmt, fmt1, fmt2, playsel_string, cmdinfo, playlist_vid_cmdinfo;
		std::string media_title, argset, rate, progtext, sub_langs, sub_format;
		std::thread dl_thread, info_thread;
		DWORD dl_thread_id {0}, info_thread_id {0};
		unsigned idx_error {0}, ratelim_unit {0}, com_chap {0}, prog_amount {1000}, progval {0}, progval_shadow {0};
		nana::timer timer_proc;

		bool btnfmt_visible() { return pgui->get_place().field_visible("btn_ytfmtlist"); }
		disk_space::estimate storage_estimate(const queue_view::changes &preview = {}) const;
		bool using_custom_fmt() const { return cbargs && (argset.find("-f ") != -1 || argset.find("--format ") != -1); }
		int playlist_selected();
		bool vidinfo_contains(std::string key);
		void apply_playsel_string();
		bool browse_for_filename();
		void from_json(const nlohmann::json &j);
		void to_json(nlohmann::json &j, bool include_output = true);
		bool is_playlist() const noexcept { return is_gen_playlist || is_ytplaylist || is_bcplaylist || is_scplaylist; }
		bool is_collection() const noexcept { return is_playlist() || is_ytchan || is_yttab || is_bcchan; }
		bool is_unknown() const noexcept { return !is_playlist() && !is_ytlink && !is_ytchan && !is_bclink && !is_yttab; }
	};

	class gui_bottoms
	{
		std::list<std::wstring> insertion_order;
		std::map<std::wstring, std::unique_ptr<gui_bottom>> bottoms;
		GUI *gui {nullptr};

	public:
		gui_bottoms(GUI *g) : gui {g} { add(L""); }
		auto contains(std::wstring key) { return bottoms.contains(key); }
		gui_bottom &at(std::wstring key) { return *bottoms.at(key); }
		gui_bottom &at(std::string key) { return *bottoms.at(nana::to_wstring(key)); }
		gui_bottom &at(int idx);
		gui_bottom &at(int idx) const;
		auto url_at(int idx);
		gui_bottom &current()
		{
			if(bottoms.size() == 1)
				return *bottoms.at(L"");
			return at(gui->qurl); 
		}
		auto begin() noexcept { return bottoms.begin(); }
		const auto begin() const noexcept { return bottoms.begin(); }
		auto rbegin() noexcept { return bottoms.rbegin(); }
		auto end() noexcept { return bottoms.end(); }
		auto rend() noexcept { return bottoms.rend(); }
		const auto end() const noexcept { return bottoms.end(); }
		auto size() const noexcept { return bottoms.size(); }
		gui_bottom *back() const;
		unsigned joinable_dl_threads() const;
		unsigned joinable_info_threads(bool active = false) const;
		unsigned total_threads() const;
		int index(std::wstring url) const;

		void show(std::wstring key);
		gui_bottom &add(std::wstring url);
		void erase(std::wstring url);
		void propagate_cb_options(const gui_bottom &srcbot);
		void propagate_args_options(const gui_bottom &srcbot);
		void propagate_misc_options(const gui_bottom &srcbot);
	};


	class Outbox : public widgets::Textbox
	{
		std::map<std::wstring, std::string> buffers {{L"", ""}};
		std::wstring current_;
		std::thread thr;
		std::thread::id main_thread_id;
		bool working {false};
		GUI *pgui {nullptr};
		nana::timer t_selcopy_flash, t_cmdcopy_flash;

	public:

		std::map<std::wstring, std::string> commands;

		Outbox() : Textbox() {};

		Outbox(GUI *parent, bool visible = true)
		{
			create(parent, visible);
		}

		~Outbox()
		{
			if(thr.joinable())
			{
				working = false;
				thr.join();
			}
		}

		void create(GUI *parent, bool visible = true);
		void show(std::wstring url);
		void erase(std::wstring url);
		void append(std::wstring url, std::string text);
		void caption(std::string text, std::wstring url = L"");
		auto caption() const { return textbox::caption(); }
		const auto &current_buffer() { return buffers[current_]; }
		const auto &buffer(std::wstring url) { return buffers[url]; }
		void buffer(std::wstring url, std::string buf) { buffers[url] = buf; }
		void current(std::wstring url) { current_ = url; }
		auto current() { return current_; }
		void clear(std::wstring url = L"");

		void append(std::wstring url, std::wstring text)
		{
			append(url, nana::to_utf8(text));
		}

		void caption(std::wstring text, std::wstring url = L"")
		{
			caption(nana::to_utf8(text), url);
		}
	};


	gui_bottoms bottoms {this};
	Outbox outbox {this};
	widgets::Overlay overlay {*this, &outbox};
	nana::panel<false> queue_panel {*this};
	nana::place plc_queue {queue_panel};
	widgets::Listbox lbq {queue_panel, &g_exiting};
	widgets::Label l_queue_size {queue_panel, l10n::tr("Remaining: 0 B")};
	widgets::Button btn_qact {queue_panel, l10n::tr("Queue actions"), true}, btn_settings {queue_panel, l10n::tr("Settings"), true};
	widgets::Button btn_add_links {queue_panel, l10n::tr("Add links...")}, btn_disk_space {queue_panel, l10n::tr("Disk space...")};
	widgets::Button btn_start_queue {queue_panel, l10n::tr("Start queue")}, btn_stop_queue {queue_panel, l10n::tr("Stop queue")};
	std::wstring qurl;
	// Keep lbq as the canonical job list for worker messages, export and scheduling.
	nana::panel<true> table {queue_panel.handle()}, inspector {queue_panel.handle()};
	nana::panel<true> table_scroll;
	queue_view::scrollbar scroll;
	void scroll_to(size_t first);
	nana::timer slide_editor, activity_timer;
	nana::panel<true> activity {queue_panel.handle()};
	nana::paint::image activity_gear;
	std::wstring activity_title, activity_item, activity_percent;
	size_t processed {};
	void show_activity(size_t running, size_t waiting, std::wstring name, std::wstring progress);
	widgets::Button btn_parallel {queue_panel, l10n::tr("Parallel: 1"), true};
	int slide_step {};
	nana::place inspector_layout {inspector};
	widgets::Label queue_title {queue_panel, l10n::tr("Queue: 0")}, queue_status {queue_panel, l10n::tr("Ready")};
	widgets::Button btn_view {queue_panel, l10n::tr("View"), true};
	widgets::Label edit_title {inspector, l10n::tr("Download options")}, edit_count {inspector, ""},
		edit_output {inspector, l10n::tr("Output")}, edit_height {inspector, l10n::tr("Max height")}, edit_container {inspector, l10n::tr("Video container")},
		edit_folder {inspector, l10n::tr("Destination")}, edit_path {inspector, ""}, edit_size {inspector, ""};
	widgets::Combox batch_mode {inspector}, batch_height {inspector}, batch_container {inspector};
	widgets::Button batch_browse {inspector, l10n::tr("Browse..."), true}, batch_default {inspector, l10n::tr("Default"), true},
		batch_apply {inspector, l10n::tr("Apply changes"), true}, batch_cancel {inspector, l10n::tr("Cancel"), true};
	std::vector<queue_view::row> view_rows;
	std::vector<queue_view::line> view_lines;
	queue_view::folders folded;
	std::set<std::wstring> editing;
	queue_view::changes draft;
	std::wstring range_anchor;
	bool detailed {false}, advanced {false}, inspector_open {false}, loading_editor {false}, stopping_button {false};
	int hover_line {-1};
	void make_queue_view();
	void style_queue();
	void rebuild_view(bool force = false);
	void arrange_table();
	void draw_table(nana::paint::graphics &graph);
	void table_click(const nana::arg_mouse &arg);
	void select_view(const std::set<std::wstring> &keys);
	void quick_edit(const std::wstring &key, bool folder, nana::point pos);
	void commit_edits(const std::set<std::wstring> &keys, const queue_view::changes &patch);
	void refresh_inspector();
	void show_view_menu();
	bool table_key(WPARAM key);
	void show_stop_button(bool active);
	widgets::path_label l_url {queue_panel, &qurl};


/*** bottom ***/

	widgets::Group gpopt {*this, l10n::tr("Download options")};
	nana::place plcopt {*this};
	widgets::Textbox tbrate {gpopt};
	widgets::Progress prog {*this, this};
	widgets::Button btn_ytfmtlist {*this, l10n::tr("Select formats")}, btndl {*this, l10n::tr("Start download")}, btnlabel {gpopt}, btnerase {gpopt},
		btnq {*this, l10n::tr("Show output")}, btncopy {*this, l10n::tr("Apply options to all queue items")};
	widgets::Label l_out {gpopt, l10n::tr("Download folder:")}, l_rate {gpopt, l10n::tr("Download rate limit:")}, l_chap {gpopt, l10n::tr("Chapters:")};
	widgets::path_label l_outpath {gpopt, &conf.outpath};
	widgets::Combox com_rate {gpopt}, com_args {gpopt}, com_chap {gpopt};
	widgets::Combox com_mode {gpopt}, com_height {gpopt};
	widgets::Label l_mode {gpopt, l10n::tr("Output:")}, l_height {gpopt, l10n::tr("Max height:")};
	widgets::Button btn_tracks {gpopt, l10n::tr("Subtitle tracks")};
	widgets::cbox cbkeyframes {gpopt, l10n::tr("Force keyframes at cuts")}, cb_save_subs {gpopt, l10n::tr("Save subtitle files")},
		cbsubs {gpopt, l10n::tr("Embed subtitles")}, cbthumb {gpopt, l10n::tr("Embed thumbnail")},
		cbtime {gpopt, l10n::tr("File modification time = time of writing")}, cbargs {gpopt, l10n::tr("Custom arguments:")};
	widgets::Separator separator {*this};
	widgets::Expcol expcol {*this};

	void show_btncopy(bool show);
	void show_btnfmt(bool show);

/*************/

	widgets::conf_page updater;	
	widgets::Label l_ver, l_ver_ytdlp, l_ver_ffmpeg, l_ver_deno, l_channel, l_ytdlp, l_ffmpeg, l_deno;
	widgets::path_label l_ytdlp_path, l_ffmpeg_path;
	widgets::Text l_vertext, l_ytdlp_text, l_ffmpeg_text, l_deno_text;
	widgets::Button btn_copy_engine, btn_check_engine, btn_update_ytdlp, btn_update_ffmpeg, btn_update_deno;
	widgets::cbox cb_check_engine, cb_chan_stable, cb_chan_nightly, cb_ffplay;
	nana::radio_group rgp_chan;
	widgets::Progress prog_updater_misc, prog_updater_deno;
	widgets::Separator sep1, sep2, sep3;
	nana::timer updater_t1, updater_t2, updater_t3;
	bool updater_working {false}, updater_working_deno {false};

	widgets::Title fm_alert_title;
	widgets::Text fm_alert_text;

	void updater_init_page(nana::window parent_for_msgbox);
	void updater_display_version_ffmpeg();
	void updater_display_version_ytdlp();
	engine::status engine_status;
	engine::progress engine_work;
	std::future<engine::status> engine_check;
	std::future<std::string> engine_install;
	std::string engine_message;
	std::atomic_bool manifest_sizes {true};
	bool engine_page {false}, engine_was_busy {false};
	fs::path engine_path() const;
	bool engine_in_use();
	void check_engine(bool online);
	void install_engine();
	void poll_engine();
	engine::progress tool_work;
	std::future<bool> tool_install;
	fs::path tool_target;
	unsigned tool_total {};
	void start_tool_update(fs::path, unsigned);
	void poll_tool_update();
	void updater_display_version_deno();
	void updater_update_deno(themed_form &parent);
	void updater_update_ffmpeg(fs::path target);
	bool updater_check_paths(bool ffmpeg_only);
	void fm_settings(bool open_updater = false);
	void fm_settings_info(nana::window owner, nana::window page, unsigned height);
	void fm_json(nana::window parent = nullptr, const nlohmann::json *j = nullptr, const std::string key_path_to_expand = "");
	void fm_sections();
	void fm_playlist();
	bool warn_locked(const std::wstring &key);
	void fm_formats();
	void fm_streams();
	void fm_subs();
	void fm_add_links(std::wstring text = {});
	void add_external_link(const std::wstring &url);
	bool fm_playlist_intake(nana::window parent, const std::wstring &url, const playlists::link &link,
		const playlists::keys &taken, std::vector<playlists::job> &jobs, bool mixed);
	void fm_suspend();
	void fm_colors(themed_form &parent);
	std::unique_ptr<themed_form> fm_alert(std::string main, std::string sub, bool show = true);
	std::pair<bool, std::string> input_box(nana::window owner, std::string caption, std::string prompt, std::string init_text = "");

	enum class removal { selected, group, completed, all };
	void confirm_removal(removal scope);
	void queue_make_listbox();
	void backup_queue(bool importing);
	void update_queue_size();
	bool check_disk_space(const std::unordered_set<std::wstring> &targets = {});
	void queue_pop_menu(int x, int y);
	bool queue_options_editable(nana::listbox::item_proxy item);
	void update_queue_options_caption();
	template<typename T>
	void apply_queue_option(T gui_bottom::*option, const T &value)
	{
		if(loading_cached_items)
			return;
		if(conf.common_dl_options || bottoms.size() == 1)
		{
			bottoms.current().*option = value;
			return;
		}
		for(const auto &pos : lbq.selected())
		{
			auto item {lbq.at(pos)};
			if(queue_options_editable(item))
				bottoms.at(item.value<lbqval_t>().url).*option = value;
		}
	}

	template<typename T>
	void set_media_option(T gui_bottom::*option, const T &value)
	{
		if(loading_cached_items || bot_showing)
			return;
		if(!lbq.item_count())
			bottoms.current().*option = value;
		for(size_t cat {0}; cat < lbq.size_categ(); ++cat)
			for(auto item : lbq.at(cat))
				if((conf.common_dl_options || item.selected()) && queue_options_editable(item))
					bottoms.at(item.value<lbqval_t>().url).*option = value;
	}
	void update_media_controls();

	void make_columns_menu(nana::menu *m = nullptr);
	void start_download(std::wstring url);
	void make_form();
	void make_form_bottom();
	void make_message_handlers();
	bool apply_theme(bool dark);
	void get_latest_ffmpeg(nana::window parent_for_msgbox);
	void get_latest_deno(nana::window parent_for_msgbox);
	void get_versions();
	void get_version_deno();
	void get_version_ffmpeg(bool auto_detach = true);
	bool is_ytlink(std::wstring url);
	bool is_ytchan(std::wstring url);
	bool is_scplaylist(std::wstring url);
	void make_updater_page(themed_form &parent);
	void show_queue(bool freeze_redraw = true);
	void show_output();
	void add_url(std::wstring url, bool refresh = false, bool saveq = true, const size_t cat = 0, bool restoring = false, const batch_options *options = nullptr,
		const playlists::origin &source = {});
	void taskbar_overall_progress();
	enum class download_action { start, stop, retry };
	download_action selection_action {download_action::start};
	void on_btn_dl();
	void request_downloads(bool selected_only, bool retry = false);
	void stop_downloads(bool selected_only);
	void update_download_controls();
	void pump_downloads();
	bool lbq_has_scrollbar();
	void adjust_lbq_headers();
	void write_settings() { events().unload.emit({}, *this); }
	bool ffmpeg_location_in_conf_file();
	bool queue_save();
	bool queue_save_data();
	void queue_save_item(gui_bottom &bottom, const qline_t &columns, bool include_output = false);

	std::unordered_map<std::string, std::pair<std::string, std::string>> sblock_infos
	{
		{"all", {l10n::tr("All"), l10n::tr("Select this to indicate all categories.")}},
		{"sponsor", {"Sponsor", l10n::tr("Segments promoting a product or service not directly related to the creator.")}},

		{"intro", {l10n::tr("Intermission/Intro Animation"), l10n::tr("Segments typically found at the start of a video that include an animation, "
		          "still frame or clip which are also seen in other videos by the same creator. This can include livestream pauses "
		          "with no content\n(looping animations or chat windows) and Copyright / Fair Use disclaimers.")}},

		{"outro", {l10n::tr("Endcards/Credits (Outro)"), l10n::tr("Typically near or at the end of the video when the credits pop up and/or endcards are shown.")}},

		{"selfpromo", {l10n::tr("Unpaid/Self Promotion"), l10n::tr("Segments promoting a product or service that is directly related to the creator themselves.\n"
		              "This usually includes merchandise or promotion of monetized platforms.")}},

		{"preview", {l10n::tr("Preview/Recap"), l10n::tr("Collection of clips that show what is coming up in in this video or other videos in a series.")}},

		{"hook", {l10n::tr("Hook/Greetings"), l10n::tr("Narrated trailers for the upcoming video, greetings and goodbyes. Does not include conclusions with information.")}},

		{"filler", {l10n::tr("Filler Tangent/Jokes"), l10n::tr("Tangential scenes added only for filler or humor, that are not required to understand the main "
		           "content of the video. This can also include: Timelapses / B-Roll, Fake Sponsors and slow-motion clips that do not provide "
		           "any context or are used as replays or B-roll.")}},

		{"interaction", {l10n::tr("Interaction Reminder (Subscribe)"), l10n::tr("Explicit reminders to like, subscribe or interact with them on any paid or "
			            "free platform(s)\n(e.g. click on a video).")}},

		{"music_offtopic", {l10n::tr("Music: Non-Music Section"), l10n::tr("Section devoid of music in videos which feature music as the primary content.")}},
		{"poi_highlight", {l10n::tr("Highlight"), l10n::tr("A point of interest in the video, possibly the most important part of the video.")}},
		{"chapter", {l10n::tr("Chapter"), l10n::tr("Chapters designated by SponsorBlock (presumably in a video that doesn't have chapters otherwise).")}}
	};

	public:

	gui_bottoms &botref() { return bottoms; }
	unsigned res_options_size() { return com_res_options.size(); }

	void init_qitems();

	std::string argset_without_label(const std::string &text)
	{
		if(!text.empty() && text[0] == '[')
		{
			auto pos {text.find(']')};
			if(pos != -1)
			{
				auto pos2 {text.find_first_not_of(" \t", ++pos)};
				if(pos2 != -1)
					return text.substr(pos2);
			}
		}
		return text;
	}


	std::string label_from_argset(const std::string &text)
	{
		if(text.starts_with('['))
		{
			auto pos {text.find(']')};
			if(pos != -1)
				return text.substr(1, pos - 1);
		}
		return "";
	}


	HRESULT STDMETHODCALLTYPE DragEnter(IDataObject*, DWORD, POINTL, DWORD*) override;
	HRESULT STDMETHODCALLTYPE DragLeave() override;
	HRESULT STDMETHODCALLTYPE DragOver(DWORD, POINTL, DWORD*) override;
	HRESULT STDMETHODCALLTYPE Drop(IDataObject*, DWORD, POINTL, DWORD*) override;
	// This drop target is owned by the main window and revoked before its destruction.
	std::atomic_ulong drag_refs {1};
	ULONG STDMETHODCALLTYPE AddRef() override { return ++drag_refs; }
	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void**) override;
	ULONG STDMETHODCALLTYPE Release() override { return --drag_refs; }
};
