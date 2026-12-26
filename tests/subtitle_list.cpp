#include "../ytdlp-interface/subtitle_list.hpp"
#include <cassert>

int main()
{
	using namespace subtitle_list;
	assert(languages("pl,en") == languages("pl, en"));
	assert(languages("  PL, en,\t pl,  ") == (std::set<std::string>{"pl","en"}));
	assert(languages(" , \t\r\n").empty());
	auto tracks = json::array({{{"name", "Track"}}});
	json info = {{"subtitles", {{"fr",tracks}, {"live_chat",tracks}}},
		{"automatic_captions", {{"fr",tracks}, {"en-orig",tracks}, {"pl",tracks},
			{"pt-BR",tracks}, {"de",tracks}, {"es",json::array()}}}};
	assert(language(info) == "en");
	auto all = list(info, "", {});
	assert(all.size() == 5 && all[0].code == "fr" && all[0].primary);
	assert(std::count_if(all.begin(), all.end(), [](const track &t){ return t.primary; }) == 2);
	auto filtered = list(info, "PL, pt", {"de"});
	assert(filtered.size() == 5 && filtered[1].checked && !filtered[1].primary);
	assert(list(info, "PL", {}).size() == 3);
	info["language"] = "pl";
	info["requested_formats"] = json::array({{{"language","pt_BR"}, {"acodec","aac"}}});
	assert(language(info) == "pt-br");
	auto selected = list(info, "xy", {});
	assert(selected.size() == 2 && selected.back().code == "pt-BR" && selected.back().primary);
	assert(list(json{}, "", {}).empty());
}
