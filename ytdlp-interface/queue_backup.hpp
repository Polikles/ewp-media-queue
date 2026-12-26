#pragma once

#include <algorithm>
#include <limits>
#include <string>
#include <unordered_set>
#include "media_estimate.hpp"

namespace queue_backup
{
	using nlohmann::json;
	inline constexpr size_t max_bytes = 32 * 1024 * 1024;
	inline constexpr size_t max_rows = 1000;

	inline void require(bool valid)
	{
		if(!valid) throw std::invalid_argument("Invalid queue backup");
	}

	inline json create()
	{
		return {{"type", "ewp-media-queue"}, {"version", 1}, {"items", json::array()}};
	}

	// Only portable choices travel with a row. Never accept a cache record,
	// output receipts, engine commands or a proposed executable from a backup.
	inline json choices(const json &source)
	{
		json settings = json::object();
		for(auto key : {"outpath", "outfile", "tbrate", "com_rate", "cbtime", "cbsubs", "com_chap",
			"cbkeyframes", "cbthumb", "output_mode", "max_height", "container", "quality", "save_subs",
			"sub_langs", "sub_format", "strfmt", "use_strfmt", "fmt1", "fmt2", "sections", "playsel_string"})
			if(source.contains(key)) settings[key] = source.at(key);
		if(source.contains("playlist_source"))
		{
			const auto &origin = source.at("playlist_source");
			settings["playlist_source"] = {{"url", origin.at("url")}, {"position", origin.at("position")}};
		}
		if(source.value("cbargs", false) && !source.value("com_args", "").empty())
			settings["custom_arguments"] = source.at("com_args");
		return settings;
	}

	inline std::string text(const json &value, size_t limit = 32767)
	{
		const auto &s = value.get_ref<const std::string &>();
		require(s.size() <= limit && std::none_of(s.begin(), s.end(), [](unsigned char ch) { return ch < 32 || ch == 127; }));
		return s;
	}

	inline void number(const json &value, unsigned maximum)
	{
		require(value.is_number_integer() && value >= 0 && value <= maximum);
	}

	inline std::string status(std::string value)
	{
		if(value == "done" || value == "skip" || value == "error" || value == "queued") return value;
		return "stopped";
	}

	// Rebuild the recovery schema from validated fields. A fresh inspection
	// obtains current formats rather than carrying expiring media URLs across.
	inline json recovery(const json &entry)
	{
		const auto &options = entry.at("options");
		auto data = choices(options);
		const auto state = text(entry.at("status"));
		require(state == status(state));
		const auto folder = text(data.at("outpath"));
		require(!folder.empty() && folder.find('"') == folder.npos);
		if(data.contains("outfile")) require(text(data.at("outfile")).find('"') == std::string::npos);
		for(auto key : {"cbtime", "cbsubs", "cbkeyframes", "cbthumb", "save_subs"})
			require(data.at(key).is_boolean());
		const auto &mode = data.at("output_mode");
		require(mode.is_string() && json(mode.get<output_mode>()) == mode);
		number(data.at("container"), 2);
		number(data.at("quality"), 2);
		number(data.at("com_rate"), 1);
		number(data.at("com_chap"), 2);
		number(data.at("max_height"), (std::numeric_limits<unsigned>::max)());
		const auto h = data.at("max_height").get<unsigned>();
		require(h <= 16384 || h == (std::numeric_limits<unsigned>::max)());
		require(text(data.at("tbrate"), 32).find_first_not_of("0123456789.,") == std::string::npos);
		const std::string ids = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-.+";
		for(auto key : {"strfmt", "fmt1", "fmt2", "sub_format", "sub_langs"})
			if(data.contains(key))
			{
				auto value = text(data.at(key), 4096);
				require(value.find_first_not_of(ids + ",@/") == value.npos && !value.starts_with("-"));
			}
		if(data.contains("strfmt")) require(data.at("use_strfmt").is_boolean());
		if(data.contains("playsel_string"))
			require(text(data.at("playsel_string")).find_first_not_of("0123456789,:") == std::string::npos);
		if(data.contains("playlist_source"))
		{
			const auto &origin = data.at("playlist_source");
			text(origin.at("url"));
			number(origin.at("position"), (std::numeric_limits<unsigned>::max)());
		}
		if(data.contains("sections"))
		{
			require(data.at("sections").is_array());
			for(const auto &pair : data.at("sections"))
			{
				require(pair.is_array() && pair.size() == 2);
				for(const auto &bound : pair) require(text(bound, 32).find_first_not_of("0123456789.:") == std::string::npos);
			}
		}
		data.erase("custom_arguments");
		data["cbargs"] = false;
		data["com_args"] = options.contains("custom_arguments") ? text(options.at("custom_arguments")) : "";
		data["progtext"] = "";
		data["progval"] = data["progval_shadow"] = 0;
		data["prog_amount"] = 1000;
		data["media_title"] = text(entry.at("title"));
		data["columns"] = {{"title", data["media_title"]}, {"status", state}, {"ext", text(entry.at("format"))},
			{"fsize", state == "done" ? text(entry.at("size")) : "---"}};
		if(state == "done")
		{
			data["history_only"] = true;
			data["keep_completed"] = true;
		}
		else if(state != "error") data["pending_inspection"] = true;
		return data;
	}

	template<class ValidURL>
	void validate(const json &root, ValidURL valid_url)
	{
		require(root.at("type") == "ewp-media-queue" && root.at("version") == 1);
		const auto &items = root.at("items");
		require(items.is_array() && !items.empty() && items.size() <= max_rows);
		std::unordered_set<std::string> urls;
		for(const auto &entry : items)
		{
			const auto url = text(entry.at("url"));
			require(valid_url(url) && urls.insert(url).second);
			const auto data = recovery(entry);
			if(data.contains("playlist_source")) require(valid_url(text(data.at("playlist_source").at("url"))));
		}
	}
}
