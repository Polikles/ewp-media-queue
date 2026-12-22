#include "../ytdlp-interface/intake.hpp"

#include <cassert>
#include "../ytdlp-interface/queue_export.hpp"

int main()
{
	auto queued = [](const std::wstring &url) { return url == L"https://example.org/old"; };
	auto result = intake::parse(
		L"\uFEFF https://example.org/one?a=1,2&list=abc, https://example.org/second\r\n"
		L"\thttp://127.0.0.1:8080/a,b\t\n\ninvalid link, http://, https://example.org/old\r"
		L"https://example.org/second\nhttps://example.org/last#chapter", queued);
	assert((result.urls == std::vector<std::wstring> {
		L"https://example.org/one?a=1,2&list=abc", L"https://example.org/second",
		L"http://127.0.0.1:8080/a,b", L"https://example.org/last#chapter"}));
	assert(result.issues.size() == 4);
	assert(result.issues[0].starts_with(L"Line 4, entry 1"));
	assert(result.issues[1].starts_with(L"Line 4, entry 2"));
	assert(result.issues[2].ends_with(L"already in queue"));
	assert(result.issues[3].ends_with(L"duplicate link"));
	assert(intake::parse(L"\r\n \t\n", queued).urls.empty());
	assert(intake::parse(L"https://example.org/one", queued).urls.size() == 1);
	auto annotated = intake::parse(
		L"\uFEFF# course, https://example.org/disabled\r\n \t# group, invalid\n \t\n"
		L"https://example.org/one#chapter, https://example.org/two\r"
		L"bad link\r\n# end, https://example.org/disabled", queued);
	assert((annotated.urls == std::vector<std::wstring>{
		L"https://example.org/one#chapter", L"https://example.org/two"}));
	assert(annotated.issues.size() == 1 && annotated.issues[0].starts_with(L"Line 5, entry 1"));
	auto empty = intake::parse(L"\n# only comments, https://example.org/hidden\n  # last", queued);
	assert(empty.urls.empty() && empty.issues.empty());
	auto exported = queue_export::batch({
		{"https://example.org/one#chapter", true, false, false},
		{"https://example.org/two", true, false, false}}, queue_export::scope::all);
	assert(exported && intake::parse(std::wstring(exported->begin(), exported->end()), queued).urls == annotated.urls);
	for(auto value : {L"ftp://example.org", L"https:///path", L"https://x/a\"b", L"https://x/a b", L"--version"})
		assert(!intake::valid_url(value));
}
