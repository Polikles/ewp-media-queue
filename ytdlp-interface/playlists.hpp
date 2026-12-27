#pragma once

#include "intake.hpp"
#include "json.hpp"

namespace playlists
{
	enum class tab_kind { channel, section, recordings };

	// Only called for URLs that have already been classified as YouTube channels.
	inline tab_kind channel_tab(std::wstring_view url)
	{
		url = url.substr(0, url.find_first_of(L"?#"));
		while(url.ends_with(L'/')) url.remove_suffix(1);
		const auto slash = url.rfind(L'/');
		if(slash == url.npos) return tab_kind::channel;
		const auto suffix = url.substr(slash + 1);
		for(auto name : {L"videos", L"shorts", L"streams", L"podcasts", L"releases"})
			if(suffix == name) return tab_kind::recordings;
		for(auto name : {L"featured", L"playlists", L"community"})
			if(suffix == name) return tab_kind::section;
		return tab_kind::channel;
	}

	struct origin
	{
		std::wstring url;
		size_t position {};
	};

	struct job
	{
		std::wstring url;
		origin source;
	};

	struct link
	{
		std::wstring video_id, list_id;
		size_t index {};
	};

	inline bool identifier(std::wstring_view value)
	{
		return !value.empty() && value.find_first_not_of(
			L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_") == value.npos;
	}

	// Parse the authority and exact query keys. A list= parameter on another site
	// or inside a fragment must never turn a normal link into a YouTube request.
	inline link youtube(std::wstring_view url)
	{
		if(!intake::valid_url(url)) return {};
		url.remove_prefix(url.find(L"://") + 3);
		std::wstring host {url.substr(0, url.find_first_of(L"/?#"))};
		url.remove_prefix(host.size());
		for(auto &c : host)
			if(c >= L'A' && c <= L'Z') c += L'a' - L'A';
		if(host.starts_with(L"www.")) host.erase(0, 4);
		const bool shortened = host == L"youtu.be";
		if(!shortened && host != L"youtube.com" && host != L"m.youtube.com" &&
			host != L"music.youtube.com" && host != L"youtube-nocookie.com") return {};

		url = url.substr(0, url.find(L'#'));
		auto path = url.substr(0, url.find(L'?'));
		auto query = url.substr(path.size());
		if(path.ends_with(L'/')) path.remove_suffix(1);
		link result;
		while(!query.empty())
		{
			query.remove_prefix(1);
			auto field = query.substr(0, query.find(L'&'));
			if(field.starts_with(L"list=") && result.list_id.empty())
				result.list_id = field.substr(5);
			if(field.starts_with(L"v=") && result.video_id.empty())
				result.video_id = field.substr(2);
			// A link may be accepted before enumeration finishes. The index is
			// only a display hint and never identifies the video to download.
			if(!result.index && field.starts_with(L"index=") && field.size() <= 15)
			{
				auto digits = field.substr(6);
				if(digits.find_first_not_of(L"0123456789") == digits.npos)
					for(auto c : digits) result.index = result.index * 10 + (c - L'0');
			}
			query.remove_prefix(field.size());
		}
		if(shortened || path.starts_with(L"/shorts/") || path.starts_with(L"/embed/") ||
			path.starts_with(L"/live/") || path.starts_with(L"/v/"))
			result.video_id = path.substr(path.rfind(L'/') + 1);
		else if(path != L"/watch" && path != L"/playlist")
			return {};
		if(result.video_id.size() != 11 || !identifier(result.video_id)) result.video_id.clear();
		return result;
	}

	inline std::wstring watch(std::wstring_view id)
	{
		return L"https://www.youtube.com/watch?v=" + std::wstring(id);
	}

	inline std::wstring key(const std::wstring &url)
	{
		const auto parsed = youtube(url);
		return parsed.video_id.empty() || !parsed.list_id.empty() ? url : watch(parsed.video_id);
	}

	struct entry
	{
		size_t position {};
		std::wstring id;
		std::string title, reason;
		bool available() const { return reason.empty(); }
	};

	struct listing
	{
		std::string title;
		std::vector<entry> entries;
	};

	inline std::string field(const nlohmann::json &item, const char *name)
	{
		auto it = item.find(name);
		return it != item.end() && it->is_string() ? it->get<std::string>() : "";
	}

	using keys = std::unordered_set<std::wstring>;

	// Use only validated IDs from the flat list. Signed stream URLs and mutable
	// playlist indices are never used as job targets.
	inline listing read(const std::string &output, const keys &taken)
	{
		const auto first = output.find('{'), last = output.rfind('}');
		if(first == output.npos || last == output.npos || last < first) return {};
		const auto json = nlohmann::json::parse(output.begin() + first, output.begin() + last + 1, nullptr, false);
		if(json.is_discarded() || !json.contains("entries") || !json["entries"].is_array()) return {};

		listing result {field(json, "title"), {}};
		keys seen;
		for(const auto &item : json["entries"])
		{
			const auto id = field(item, "id");
			const auto access = field(item, "availability");
			entry row {result.entries.size() + 1, {id.begin(), id.end()}, field(item, "title"), {}};
			if(item.contains("playlist_index") && item["playlist_index"].is_number_unsigned() && item["playlist_index"] > 0)
				row.position = item["playlist_index"].get<size_t>();
			if(row.id.size() != 11 || !identifier(row.id) || row.title == "[Deleted video]" ||
				row.title == "[Private video]" || row.title == "[Unavailable video]" ||
				access == "private" || access == "needs_auth" || access == "subscriber_only" ||
				access == "premium_only" || access == "unavailable" || field(item, "_type") == "playlist")
				row.reason = "Unavailable";
			else if(taken.contains(watch(row.id))) row.reason = "Already added";
			else if(!seen.insert(row.id).second) row.reason = "Repeated video";
			if(row.title.empty()) row.title = row.available() ? id : "No title";
			result.entries.push_back(std::move(row));
		}
		return result;
	}
}
