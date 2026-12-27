#pragma once

#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace intake
{
	struct batch
	{
		std::vector<std::wstring> urls;
		std::vector<std::wstring> issues;
	};

	inline bool valid_url(std::wstring_view url)
	{
		if(url.starts_with(L"https://")) url.remove_prefix(8);
		else if(url.starts_with(L"http://")) url.remove_prefix(7);
		else return false;
		for(wchar_t c : url)
			if(c <= L' ' || c == 127 || c == L'"' || c == L'\\' || c == L'<' || c == L'>')
				return false;
		const auto authority = url.substr(0, url.find_first_of(L"/?#"));
		return !authority.empty() && authority.front() != L':' && authority.back() != L'@';
	}

	// A bare comma is legal in a URL. Split only on a comma followed by horizontal space.
	enum class duplicates { reject, keep };

	template<class AlreadyQueued>
	batch parse(std::wstring_view text, AlreadyQueued queued,
		const wchar_t *(*translate)(const wchar_t *) = [](const wchar_t *value) { return value; },
		duplicates repeats = duplicates::reject)
	{
		batch result;
		std::unordered_set<std::wstring> seen;
		if(text.starts_with(L'\uFEFF')) text.remove_prefix(1);
		size_t line = 1, entry = 1;
		while(!text.empty())
		{
			// A comment owns the entire physical line, even when it contains
			// comma-separated links. Never strip a fragment from a real URL.
			if(entry == 1)
			{
				auto first = text.find_first_not_of(L" \t");
				if(first != text.npos && text[first] == L'#')
				{
					auto newline = text.find_first_of(L"\r\n", first);
					if(newline == text.npos) break;
					text.remove_prefix(newline);
				}
			}
			size_t end = 0;
			while(end < text.size() && text[end] != L'\n' && text[end] != L'\r')
			{
				if(text[end] == L',' && end + 1 < text.size() &&
					(text[end+1] == L' ' || text[end+1] == L'\t'))
					break;
				++end;
			}
			auto value = text.substr(0, end);
			auto first = value.find_first_not_of(L" \t");
			if(first != std::wstring_view::npos)
			{
				std::wstring url {value.substr(first, value.find_last_not_of(L" \t") - first + 1)};
				const auto label = translate(L"Line ") + std::to_wstring(line) + translate(L", entry ") + std::to_wstring(entry);
				if(!valid_url(url))
					result.issues.push_back(label + translate(L" - expected an HTTP or HTTPS URL"));
				else if(queued(url))
					result.issues.push_back(label + translate(L" - already in queue"));
				else if(repeats == duplicates::reject && !seen.insert(url).second)
					result.issues.push_back(label + translate(L" - duplicate link"));
				else result.urls.push_back(std::move(url));
			}
			if(end == text.size()) break;
			const auto delimiter = text[end];
			text.remove_prefix(end + 1);
			if(delimiter == L',') ++entry;
			else
			{
				if((delimiter == L'\r' && text.starts_with(L'\n')) ||
				   (delimiter == L'\n' && text.starts_with(L'\r')))
					text.remove_prefix(1);
				++line;
				entry = 1;
			}
		}
		return result;
	}
}
