#pragma once

#include <algorithm>
#include <set>
#include <string>
#include <vector>
#include "json.hpp"

namespace subtitle_list
{
	using nlohmann::json;

	inline std::string normalize(std::string code)
	{
		for(char &c : code)
		{
			if(c >= 'A' && c <= 'Z') c += 'a' - 'A';
			if(c == '_') c = '-';
		}
		if(code.ends_with("-orig")) code.resize(code.size() - 5);
		return code == "und" || code == "mul" || code == "zxx" || code == "unknown" ? "" : code;
	}

	inline std::string text(const json &obj, const char *key)
	{
		auto found = obj.find(key);
		return found != obj.end() && found->is_string() ? found->get<std::string>() : std::string{};
	}

	inline std::string language(const json &info)
	{
		if(auto it = info.find("requested_formats"); it != info.end() && it->is_array())
			for(const auto &track : *it)
			{
				auto codec = text(track, "acodec"), code = normalize(text(track, "language"));
				if(!codec.empty() && codec != "none" && !code.empty()) return code;
			}
		auto lang = normalize(text(info, "language"));
		if(!lang.empty()) return lang;
		std::set<std::string> candidates;
		if(auto it = info.find("formats"); it != info.end() && it->is_array())
			for(const auto &track : *it)
			{
				auto code = normalize(text(track, "language")), codec = text(track, "acodec");
				if(!code.empty() && !codec.empty() && codec != "none" &&
					normalize(text(track, "format_note")).find("original") != std::string::npos)
					candidates.insert(code);
			}
		if(candidates.size() == 1) return *candidates.begin();
		candidates.clear();
		auto tracks = info.find("automatic_captions");
		if(tracks != info.end() && tracks->is_object())
			for(auto it = tracks->begin(); it != tracks->end(); ++it)
				if(it.key().ends_with("-orig") && !it->empty()) candidates.insert(normalize(it.key()));
		return candidates.size() == 1 ? *candidates.begin() : "";
	}

	inline std::set<std::string> languages(const std::string &input)
	{
		std::set<std::string> result;
		std::string token;
		for(char c : input + ",")
		{
			if(c == ',' || c == ' ' || c == ';' || c == '\t' || c == '\r' || c == '\n')
			{
				if(!normalize(token).empty()) result.insert(normalize(token));
				token.clear();
			}
			else token += c;
		}
		return result;
	}

	struct track
	{
		std::string code, label;
		bool primary {}, checked {};
	};

	inline std::vector<track> list(const json &info, const std::string &filter, const std::set<std::string> &selected,
		const char *(*translate)(const char *) = [](const char *value) { return value; })
	{
		std::vector<track> result;
		std::set<std::string> seen;
		const auto audio = language(info);
		const auto allowed = languages(filter);
		for(const std::string source : {"subtitles", "automatic_captions"})
		{
			auto found = info.find(source);
			if(found == info.end() || !found->is_object()) continue;
			for(auto it = found->begin(); it != found->end(); ++it)
			{
				const auto &code = it.key();
				if(code == "live_chat" || !it->is_array() || it->empty() || !seen.insert(code).second) continue;
				const auto normalized = normalize(code), base = normalized.substr(0, normalized.find('-'));
				const bool authored = source == "subtitles";
				const bool matches = !base.empty() && audio.substr(0, audio.find('-')) == base;
				const bool checked = selected.contains(code);
				if(!authored && !matches && !checked && !allowed.empty() &&
					!allowed.contains(base) && !allowed.contains(normalized)) continue;
				auto label = text(it->front(), "name");
				label = label.empty() ? code : label + " (" + code + ")";
				const auto url = text(it->front(), "url");
				const bool translated = url.find("?tlang=") != std::string::npos || url.find("&tlang=") != std::string::npos;
				label += translate(authored ? "  [author]" : translated ? "  [translated]" : "  [auto]");
				result.push_back({code, label, authored || matches, checked});
			}
		}
		return result;
	}
}
