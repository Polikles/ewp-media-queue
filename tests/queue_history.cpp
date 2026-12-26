#include "../ytdlp-interface/queue_storage.hpp"
#include <cassert>

int main()
{
	using namespace queue_storage;
	const auto directory = fs::temp_directory_path() / ("ewp-finish-" +
		std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
	assert(fs::create_directory(directory));
	const std::string url = "https://example.test/lesson";
	const auto outputs = json::array({{{"path","C:\\Demo\\lesson.mp4"}, {"identity","file-id"}}});
	{
		const store cache(directory);
		assert(cache.save_data(url, {{"columns", {{"status", "queued"}, {"title", "Test"}}}, {"outpath", "C:\\Demo"}}));
		assert(cache.complete(url, outputs, "4 MB", "mp4"));
	}
	{
		const store cache(directory);
		assert(!cache.is_done(url)); // Only explicit removal uses the old skip marker.
		const auto data = cache.read_data(url);
		assert(data.at("keep_completed") == true && data.at("outputs") == outputs);
		assert(data.at("columns").at("title") == "Test");
		assert(data.at("columns").at("status") == "done");
		assert(data.at("columns").at("fsize") == "4 MB");
		assert(data.at("columns").at("ext") == "mp4");
		assert(cache.reset(url) && !cache.has_data(url));
		assert(cache.mark_done(url) && cache.is_done(url));
		assert(cache.reset(url) && !cache.is_done(url));
	}
	assert(fs::remove(directory));
}
