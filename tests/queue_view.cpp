#include "../ytdlp-interface/queue_view.hpp"
#include <cassert>

int main()
{
	using namespace queue_view;
	scrollbar bar;
	bar.layout(77, 7, 420, 32);
	assert(bar.last == 70 && bar.top() == 0 && bar.thumb == 38);
	assert(bar.at(-1) == 0 && bar.at(191) == 35 && bar.at(500) == 70);
	bar.offset = 70;
	assert(bar.top() == 382);
	bar.layout(2, 7, 420, 32);
	assert(!bar.offset && !bar.last && !bar.at(13));
	bar.layout(10000, 5, 400, 32);
	assert(bar.thumb == 32 && bar.at(368) == 9995);
	std::vector<row> rows(5);
	for(size_t i = 0; i < rows.size(); ++i)
	{
		rows[i].key = std::to_wstring(i);
		rows[i].folder = i % 2 ? L"A" : L"Z";
		rows[i].bytes = 10;
		rows[i].included = true;
	}
	rows[0].selected = true;
	rows[1].bytes.reset();
	rows[2].included = false;
	const auto original = rows;
	auto grouped = project(rows, true, {});
	assert(grouped.size() == 7 && grouped[0].heading && grouped[0].count == 3);
	assert(grouped[0].selected == 1 && grouped[0].subtotal.bytes == 20);
	assert(grouped[1].index == 0 && grouped[2].index == 2 && grouped[3].index == 4);
	assert(grouped[4].heading && grouped[4].subtotal.unknown == 1 && grouped[4].subtotal.bytes == 10);
	auto folded = project(rows, true, {L"Z"});
	assert(folded.size() == 4 && folded[1].heading && folded[2].index == 1);
	auto plain = project(rows, false, {L"Z"});
	for(size_t i = 0; i < rows.size(); ++i) assert(!plain[i].heading && plain[i].index == i);
	assert(rows == original);
	struct job { unsigned mode, max_height; bool use_strfmt; std::wstring outpath; unsigned container {0}; };
	job first {0, 720, true, L"X"}, second {2, 0, false, L"Y"};
	changes patch;
	patch.folder = L"Z";
	patch.apply(first);
	patch.apply(second);
	assert(first.mode == 0 && first.max_height == 720 && first.use_strfmt && first.outpath == L"Z");
	assert(second.mode == 2 && second.max_height == 0 && second.outpath == L"Z");
	patch = {};
	patch.mode = 0;
	patch.height = 0;
	patch.apply(first);
	assert(!first.use_strfmt && first.max_height == 0 && first.outpath == L"Z");
	patch = {};
	patch.container = 1;
	assert(!patch.empty());
	patch.apply(first);
	assert(first.container == 1 && first.max_height == 0 && first.outpath == L"Z");
	patch.container = 0;
	patch.apply(first);
	assert(first.container == 0);
}
