#include "../ytdlp-interface/queue_export.hpp"
#include <cassert>

int main()
{
	using namespace queue_export;
	std::vector<row> queue {
		{"https://example.org/a?x=a,b&t=4", true, false, false},
		{"https://example.org/done", false, true, false},
		{"https://example.org/skip", true, false, true},
		{"https://example.org/lekcja-ó", false, false, false}
	};
	assert(batch(queue, scope::unfinished) ==
		"https://example.org/a?x=a,b&t=4\r\nhttps://example.org/lekcja-ó\r\n");
	assert(batch(queue, scope::selected) ==
		"https://example.org/a?x=a,b&t=4\r\nhttps://example.org/skip\r\n");
	assert(batch(queue, scope::all) ==
		"https://example.org/a?x=a,b&t=4\r\nhttps://example.org/done\r\n"
		"https://example.org/skip\r\nhttps://example.org/lekcja-ó\r\n");
	assert(batch({}, scope::selected)->empty());
	queue.push_back({"https://example.org/\ninvalid", false, false, false});
	assert(!batch(queue, scope::all));
	assert(batch(queue, scope::selected));
	queue.back().url = std::string("x\0y", 3);
	assert(!batch(queue, scope::unfinished));
}
