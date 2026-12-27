#include "../ytdlp-interface/engine_update.hpp"
#include <cassert>

int main()
{
	using namespace engine;
	using json = nlohmann::json;
	const std::string url = "https://github.com/denoland/deno/releases/download/v2.0.1/deno-x86_64-pc-windows-msvc.zip";
	json tool = {{"browser_download_url", url}, {"size", 1048576u}, {"digest", "sha256:" + std::string(64, 'b')}};
	const auto checked = tool_asset(tool, "denoland/deno");
	assert(checked && checked->bytes == 1048576 && "https://github.com" + checked->path == url);
	assert(!tool_asset(tool, "yt-dlp/FFmpeg-Builds"));
	for(const json &invalid : std::vector<json>{{{"size", 0u}}, {{"size", 4000000000u}}, {{"digest", nullptr}},
		{{"digest", "sha256:abc"}}, {{"browser_download_url", url + ".txt"}}})
	{
		auto bad = tool;
		bad.update(invalid);
		assert(!tool_asset(bad, "denoland/deno"));
	}
	assert(parse("2024.02.29"));
	assert(parse("2026.12.18.003030") > parse("2026.12.18.2"));
	assert(parse("2026.12.18.232715") < parse("2026.12.19"));
	for(auto invalid : {"", "2026.2.03", "2025.02.29", "2026.13.01", "2026.11.30.",
		"2026.11.30.1.1", "2026.12.12/other", "2026.12.12.999999999999"})
		assert(!parse(invalid));

	std::string digest = "sha256:" + std::string(64, 'b');
	json asset = {{"name","yt-dlp.exe"}, {"size",42}, {"digest",digest},
		{"browser_download_url","https://github.com/yt-dlp/yt-dlp/releases/download/2026.12.12/yt-dlp.exe"}};
	json data = {{"draft",false},{"tag_name","2026.12.12"},{"published_at","2026-12-13"},
		{"assets",json::array({{{"name","yt-dlp.exe.sig"}}, asset})}};
	auto read = [](const json &j) { return read_release(j.dump(), false, "yt-dlp.exe"); };
	status state;
	state.latest = read(data);
	assert(state.latest && state.latest->tag == "2026.12.12" && state.latest->bytes == 42);
	assert(!read_release(data.dump(), true, "yt-dlp.exe"));
	assert(!read_release("broken", false, "yt-dlp.exe"));
	assert(!state.available());
	state.missing = true;
	assert(state.available());
	state.missing = false;
	state.installed = "2026.11.01";
	assert(!state.available());
	state.identity = "original";
	assert(state.available());
	state.installed = "2026.12.12";
	assert(!state.available());
	state.installed = "2026.12.12.001122";
	assert(!state.available());

	for(json change : std::vector<json>{{{"size",0}}, {{"size",-1}}, {{"size",limit + 1}},
		{{"digest",nullptr}}, {{"digest","sha256:abc"}}, {{"name","yt-dlp.exe.bak"}},
		{{"browser_download_url","https://example.org/yt-dlp.exe"}}})
	{
		auto bad = data;
		bad["assets"][1].update(change);
		assert(!read(bad));
	}
	data["assets"].push_back(asset);
	assert(!read(data));
}
