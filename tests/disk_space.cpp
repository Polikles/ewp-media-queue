#include "../ytdlp-interface/media_estimate.hpp"
#include <cassert>

using namespace disk_space;

void test_media()
{
	json full = {{"formats", json::array({
		{{"format_id","a"}, {"vcodec","none"}, {"acodec","aac"}, {"asr",44100}, {"audio_channels",1}, {"filesize",30}},
		{{"format_id","s"}, {"height",720}, {"vcodec","avc"}, {"acodec","none"}, {"filesize_approx",70}},
		{{"format_id","v"}, {"height",1080}, {"vcodec","avc"}, {"acodec","none"}, {"filesize",130}}
	})}, {"duration", 2}};
	full["requested_formats"] = json::array({full["formats"][2], full["formats"][0]});
	json single = {{"duration", 2}, {"filesize", 84}, {"vcodec","avc"}, {"acodec","aac"}, {"height", 360}};

	options opt;
	auto value = media(single, opt);
	assert(value.output == 84 && value.temporary == 0);
	opt.rewrite = true;
	assert(media(single, opt).temporary == 84);
	opt.rewrite = false;
	value = media(full, opt);
	assert(value.output == 160 && value.temporary == 160);
	opt.height = 2160;
	assert(media(full, opt).output == 160); // No upscaling beyond the source's 1080p.
	opt.height = best_available;
	assert(media(full, opt).output == 160);
	opt.mode = output_mode::video_wav;
	assert(media(full, opt).output == 176604);
	opt.mode = output_mode::video_original;
	assert(media(full, opt).output == 190);
	opt.mode = output_mode::video_mp3;
	assert(!media(full, opt).output);
	opt.mode = output_mode::video;
	opt.height = 720;
	value = media(full, opt);
	assert(value.output == 100 && value.temporary == 100);
	assert(media(single, opt).temporary == 0);
	opt.height = 240;
	assert(!media(full, opt).output);
	opt.height = 0;
	opt.selector = "s+a";
	assert(media(full, opt).temporary == 100);
	opt.selector = "v+mergeall";
	assert(media(full, opt).output == 160);
	opt.selector = "v";
	assert(media(full, opt).temporary == 0);
	opt.selector = "no-such-format";
	assert(!media(full, opt).output);

	opt.mode = output_mode::wav;
	value = media(full, opt);
	assert(value.output == 176444 && value.temporary == 30);
	value = media(single, opt);
	assert(value.output == 384044 && value.temporary == 84);
	single.erase("filesize");
	value = media(single, opt);
	assert(value.output == 384044 && !value.temporary);
	opt.mode = output_mode::original_audio;
	value = media(full, opt);
	assert(value.output == 30 && value.temporary == 30);
	opt.mode = output_mode::mp3;
	value = media(full, opt);
	assert(!value.output && value.temporary == 30);
	opt.mode = output_mode::subtitles;
	value = media(full, opt);
	assert(!value.output && value.temporary == 0);
	json lesson = {{"duration", 7200}, {"formats", json::array({
		{{"format_id","a"}, {"acodec","opus"}, {"vcodec","none"}, {"abr",128}},
		{{"format_id","v"}, {"vcodec","avc"}, {"acodec","none"}, {"vbr",1152}, {"height",1080}}
	})}};
	const auto expected = 1152000000u;
	assert(media(lesson, {}).output == expected);
	lesson["format_id"] = "v+a";
	assert(media(lesson, {}).output == expected);
	lesson["requested_formats"] = json::array({{{"format_id","v"}}, {{"format_id","a"}}});
	assert(media(lesson, {}).output == expected);
	lesson["formats"][1]["filesize"] = 1000000000;
	assert(media(lesson, {}).output == 1115200000);
	lesson["requested_formats"][0]["filesize"] = nullptr;
	lesson["requested_formats"][0]["filesize_approx"] = 8700000000ULL;
	assert(media(lesson, {}).output == 1115200000);
	lesson["requested_formats"][0].erase("filesize_approx");
	json replay = {{"format_id", "combined"}, {"filesize_approx", 8700000000ULL},
		{"formats", json::array({{{"format_id","combined"}, {"filesize",1940000000}}})}};
	assert(media(replay, {}).output == 1940000000);
	lesson["formats"][1].erase("filesize");
	lesson["formats"][1].erase("vbr");
	lesson["tbr"] = 128;
	assert(!media(lesson, {}).output);
	assert(!media_bytes({{"duration",10}, {"abr",128}, {"vcodec","avc"}}));
	assert(media_bytes({{"duration",10}, {"tbr",800}}) == 1000000);
	assert(media_bytes({{"duration",10}, {"tbr",800}, {"filesize_approx", 501}}) == 501);
	assert(!media_bytes({{"duration",1e100}, {"tbr",1e100}}));
	assert(!media_bytes({{"filesize",-1}, {"filesize_approx", nullptr}}));
}

void test_volumes()
{
	size_t probes = 0;
	auto probe = [&](const std::wstring &path) -> destination
	{
		++probes;
		if(path == L"missing") return {L"x", path, {}};
		if(path == L"other") return {L"y", L"D", 49};
		return {L"z", L"C", path == L"alias" ? 350u : 360u};
	};
	std::vector<job> rows {
		{"1", "", L"local", {100, 30}},
		{"2", "", L"alias", {100, 50}},
		{"3", "", L"local", {100, 20}},
		{"4", "", L"other", {50, 0}},
		{"5", "", L"missing", {1, 0}}
	};
	auto result = summarize(rows, 1, probe);
	assert(result.size() == 3 && probes == 4);
	assert(result[0].output == 300 && result[0].temporary == 50 && result[0].required == 350);
	assert(result[0].disk.available == 350 && !result[0].warning());
	assert(result[1].required == 50 && result[1].warning());
	assert(!result[2].disk.available && result[2].warning());
	result = summarize(rows, 2, probe);
	assert(result[0].required == 380 && result[0].warning());
	for(auto &row : rows) row.requested = row.number == "2";
	result = summarize(rows, 0, probe);
	assert(result.size() == 1 && result.front().jobs.size() == 3 && result[0].required == 400);
	rows[0].size = {{}, 22};
	rows[1].size = {100, {}};
	rows[2].size = {100, 0, true};
	result = summarize(rows, 1, probe);
	assert(result[0].partial == 3 && result[0].required == 222);
	assert(result[0].unknown_output && result[0].unknown_temp);
	rows[0].size = {(std::numeric_limits<bytes>::max)(), 0};
	result = summarize(rows, 1, probe);
	assert(result[0].overflow && result[0].warning());
	assert(summarize({}, 1, probe).empty());
}

int main()
{
	test_media();
	test_volumes();
}
