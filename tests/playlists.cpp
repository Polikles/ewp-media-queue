#include "../ytdlp-interface/playlists.hpp"
#include <cassert>

int main()
{
	using namespace playlists;
	assert(channel_tab(L"https://youtube.com/@course") == tab_kind::channel);
	assert(channel_tab(L"https://youtube.com/@course?ref=/videos") == tab_kind::channel);
	assert(channel_tab(L"https://youtube.com/@course/playlists") == tab_kind::section);
	assert(channel_tab(L"https://youtube.com/@course/releases/?view=0") == tab_kind::recordings);
	assert(channel_tab(L"https://youtube.com/@course/streams#recent") == tab_kind::recordings);
	assert(channel_tab(L"https://youtube.com/@course/videos") == tab_kind::recordings);
	for(auto url : {
		L"https://www.youtube.com/watch?v=Lesson_A-01&list=PLabc&index=2",
		L"https://m.youtube.com/watch?list=PLabc&v=Lesson_A-01",
		L"https://music.youtube.com/watch?si=2&v=Lesson_A-01&list=PLabc#x",
		L"https://youtu.be/Lesson_A-01?list=PLabc",
		L"https://www.youtube.com/shorts/Lesson_A-01/?list=PLabc",
		L"https://www.youtube-nocookie.com/embed/Lesson_A-01?list=PLabc",
		L"http://YouTube.com/live/Lesson_A-01?list=PLabc"})
	{
		const auto parsed = youtube(url);
		assert(parsed.list_id == L"PLabc" && parsed.video_id == L"Lesson_A-01");
		assert(watch(parsed.video_id) == L"https://www.youtube.com/watch?v=Lesson_A-01");
	}
	assert(youtube(L"https://youtu.be/Lesson_A-01?list=PLabc&index=17").index == 17);
	assert(youtube(L"https://youtu.be/Lesson_A-01?list=PLabc&index=1x").index == 0);
	assert(youtube(L"https://youtu.be/Lesson_A-01?list=PLabc&index=99999999999").index == 0);
	const auto plain = youtube(L"https://www.youtube.com/playlist?list=PLabc");
	assert(plain.list_id == L"PLabc" && plain.video_id.empty());
	assert(youtube(L"https://www.youtube.com/watch?v=bad&list=PLabc").video_id.empty());
	for(auto url : {L"https://youtube.com.example.org/watch?list=PLabc",
		L"https://other.test/watch?list=PLabc", L"https://youtube.com/watch?v=Lesson_A-01#&list=PLabc",
		L"https://www.youtube.com/watch?mylist=PLabc", L"https://example.org/youtube.com/playlist?list=x"})
		assert(youtube(url).list_id.empty());

	const auto old = key(L"https://youtu.be/Lesson_B-02?si=share");
	assert(old == key(L"https://www.youtube.com/watch?v=Lesson_B-02&t=5"));
	const auto data = R"(warning
	{"title":"Course","entries":[
		{"id":"Lesson_A-01","title":"One","duration":null,"playlist_index":3},
		null,{"id":"Lesson_B-02","title":"Two"},
		{"id":"Lesson_C-03","title":"[Private video]"},
		{"id":"Lesson_D-04","availability":"needs_auth"},
		{"id":"Lesson_E-05","title":null,"availability":"unlisted"},
		{"id":"Lesson_A-01","title":"One again"},
		{"id":"Lesson_F-06","title":"[Deleted video]"},
		{"id":"invalid?x00","url":"https://other.test"},
		{"id":"Lesson_G-07","title":"Seven","url":"https://other.test/playlist?list=x"}
	]})";
	const auto list = read(data, {old});
	assert(list.entries.size() == 10 && list.title == "Course");
	assert(list.entries[0].position == 3 && list.entries[0].title == "One");
	assert(list.entries[2].reason == "Already added");
	assert(list.entries[6].reason == "Repeated video");
	std::vector<std::wstring> jobs;
	for(const auto &row : list.entries)
		if(row.available()) jobs.push_back(watch(row.id));
	assert((jobs == std::vector<std::wstring>{watch(L"Lesson_A-01"), watch(L"Lesson_E-05"), watch(L"Lesson_G-07")}));
	assert(read(R"({"entries":[{"id":"Lesson_E-05"},{"id":"Lesson_A-01"}]})", {}).entries[0].id == L"Lesson_E-05");
	assert(jobs.front() == watch(L"Lesson_A-01"));
	for(auto invalid : {"ERROR", "{}", "{bad}", R"({"entries":null})", R"({"entries":[]})"})
		assert(read(invalid, {}).entries.empty());
}
