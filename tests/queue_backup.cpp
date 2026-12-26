#include "../ytdlp-interface/queue_backup.hpp"
#include <cassert>

int main()
{
	using namespace queue_backup;
	json source = {{"outpath","C:\\Demo"}, {"tbrate",""}, {"com_rate",0}, {"cbtime",true}, {"cbsubs",false},
		{"com_chap",0}, {"cbkeyframes",false}, {"cbthumb",false}, {"output_mode",output_mode::video_mp3}, {"max_height",4294967295u},
		{"container",1}, {"quality",2}, {"save_subs",true}, {"sub_langs","pl,en"}, {"sub_format","srt"},
		{"cbargs",true}, {"com_args","--verbose"}, {"playlist_source", {{"url","https://example.test/list"},{"position",4}}},
		{"sections", json::array({json::array({"0:01","0:05"})})},
		{"outputs","private"}, {"output_buffer","private"}, {"vidinfo","private"}, {"dlcmd","private"}};
	json root = create();
	for(int i=0; i<77; ++i)
	{
		source["outpath"] = "D:\\Course " + std::to_string(i);
		root["items"].push_back({{"url","https://example.test/" + std::to_string(i)}, {"title","Lesson"},
			{"status",i == 0 ? "done" : i == 1 ? "error" : i == 2 ? "skip" : status("50%")},
			{"format","mp4"}, {"size","1 GB"}, {"options", choices(source)}});
	}
	assert(root.dump().find("private") == std::string::npos);
	auto valid = [](const std::string &s) { return s.starts_with("https://"); };
	auto copy = json::parse(root.dump());
	for(const auto mode : {output_mode::video, output_mode::original_audio, output_mode::wav, output_mode::mp3,
		output_mode::subtitles, output_mode::video_original, output_mode::video_wav, output_mode::video_mp3})
	{
		auto item = copy["items"][0];
		item["options"]["output_mode"] = mode;
		assert(recovery(item)["output_mode"].get<output_mode>() == mode);
	}
	assert(copy["items"][0]["options"]["output_mode"] == "video_mp3");
	validate(copy, valid);
	auto &rows = copy.at("items");
	auto history = recovery(rows[0]);
	assert(history.at("history_only") == true && history.at("keep_completed") == true);
	assert(history["columns"]["status"] == "done" && history["columns"]["fsize"] == "1 GB");
	assert(!history.contains("pending_inspection") && !history.contains("outputs") && !history.contains("vidinfo"));
	assert(!recovery(rows[1]).contains("pending_inspection"));
	assert(recovery(rows[2])["columns"]["status"] == "skip");
	auto last = recovery(rows[76]);
	assert(last["columns"]["status"] == "stopped" && last["pending_inspection"] == true);
	assert(last["outpath"] == "D:\\Course 76" && last["max_height"] == 4294967295u);
	assert(last["sections"] == source["sections"] && last["playlist_source"] == source["playlist_source"]);
	assert(last["cbargs"] == false && last["com_args"] == "--verbose" && !last.contains("outputs"));
	auto rejects = [&](json bad)
	{
		try { validate(bad, valid); } catch(const std::exception &) { return true; }
		return false;
	};
	auto &options = rows[75]["options"];
	options["outputs"] = "forged";
	assert(!recovery(rows[75]).contains("outputs"));
	options["tbrate"] = "1 --version";
	assert(rejects(copy));
	options["tbrate"] = "";
	options["output_mode"] = "invalid";
	assert(rejects(copy));
	options["output_mode"] = 999;
	assert(rejects(copy));
	rows[75] = rows[0];
	assert(rejects(copy));
	root["version"] = 2;
	assert(rejects(root));
}
