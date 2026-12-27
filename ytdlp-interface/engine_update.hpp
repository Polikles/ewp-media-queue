#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <charconv>
#include <chrono>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include "json.hpp"

namespace engine
{
	namespace fs = std::filesystem;
	using version = std::array<unsigned, 4>;

	// Compare actual release tags. Nightly builds and same-day revisions
	// have a fourth component that the publication date cannot represent.
	inline std::optional<version> parse(std::string_view text)
	{
		version parts {};
		for(size_t i = 0; i < parts.size(); ++i)
		{
			const auto end = text.find('.');
			const auto field = text.substr(0, end);
			if(field.empty() || (i < 3 && field.size() != (i == 0 ? 4 : 2))) return {};
			const auto last = field.data() + field.size();
			auto result = std::from_chars(field.data(), last, parts[i]);
			if(result.ec != std::errc {} || result.ptr != last) return {};
			if(end == text.npos)
			{
				if(i < 2) return {};
				break;
			}
			if(i == 3) return {};
			text.remove_prefix(end + 1);
		}
		using namespace std::chrono;
		if(parts[0] < 2000 || !(year(int(parts[0])) / parts[1] / parts[2]).ok()) return {};
		return parts;
	}

	inline std::string repo(bool nightly)
	{
		return nightly ? "yt-dlp/yt-dlp-nightly-builds" : "yt-dlp/yt-dlp";
	}

	struct release
	{
		std::string tag, path, sha256;
		unsigned bytes {};
	};

	inline constexpr unsigned limit = 128 * 1024 * 1024;

	inline std::optional<release> read_release(const std::string &body, bool nightly, const std::string &filename)
	{
		using json = nlohmann::json;
		const auto data = json::parse(body, nullptr, false);
		if(!data.is_object() || !data.contains("assets") || !data["assets"].is_array() ||
			!data.contains("tag_name") || !data["tag_name"].is_string() ||
			!data.contains("draft") || data["draft"] != false) return {};
		release result;
		result.tag = data["tag_name"].get<std::string>();
		if(!parse(result.tag)) return {};
		result.path = "/" + repo(nightly) + "/releases/download/" + result.tag + "/" + filename;
		for(const auto &asset : data["assets"])
		{
			if(!asset.is_object() || !asset.contains("name") || asset["name"] != filename) continue;
			if(result.bytes || !asset.contains("browser_download_url") ||
				asset["browser_download_url"] != "https://github.com" + result.path ||
				!asset.contains("size") || !asset["size"].is_number_unsigned() ||
				!asset.contains("digest") || !asset["digest"].is_string()) return {};
			auto size = asset["size"].get<std::uint64_t>();
			auto digest = asset["digest"].get<std::string>();
			if(!size || size > limit || digest.size() != 71 || !digest.starts_with("sha256:") ||
				digest.find_first_not_of("0123456789abcdef", 7) != std::string::npos) return {};
			result.sha256 = digest.substr(7);
			result.bytes = static_cast<unsigned>(size);
		}
		if(!result.bytes) return {};
		return result;
	}

	// Only release asset metadata from the selected project is eligible.
	inline std::optional<release> tool_asset(const nlohmann::json &entry, const std::string &project)
	{
		if(!entry.is_object() || !entry.contains("size") || !entry["size"].is_number_unsigned() ||
			!entry.contains("browser_download_url") || !entry["browser_download_url"].is_string() ||
			!entry.contains("digest") || !entry["digest"].is_string()) return {};
		const auto size = entry["size"].get<std::uint64_t>();
		const auto digest = entry["digest"].get<std::string>();
		const auto url = entry["browser_download_url"].get<std::string>();
		const std::string root = "https://github.com/" + project + "/releases/download/";
		if(!size || size > 384ULL * 1024 * 1024 || digest.size() != 71 ||
			!digest.starts_with("sha256:") || digest.find_first_not_of("0123456789abcdef", 7) != digest.npos ||
			!url.starts_with(root) || !url.ends_with(".zip") || url.find("..") != url.npos ||
			url.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-._/+", root.size()) != url.npos)
			return {};
		return release {{}, url.substr(std::string_view{"https://github.com"}.size()), digest.substr(7), static_cast<unsigned>(size)};
	}

	bool stage_archive(const release &, const fs::path &, const std::function<bool(unsigned)> &);

	struct status
	{
		fs::path target;
		bool nightly {}, missing {};
		std::string installed, identity, error;
		std::optional<release> latest;

		bool available() const
		{
			if(!latest || !error.empty()) return false;
			const auto current = parse(installed);
			return missing || (current && !identity.empty() && parse(latest->tag) > current);
		}
	};

	struct progress
	{
		std::atomic<unsigned> bytes {};
		std::atomic<bool> cancel {};
	};

	status check(fs::path target, bool nightly, bool online);
	std::string install(const status &checked, progress &work);
}
