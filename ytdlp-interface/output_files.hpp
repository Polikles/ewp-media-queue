#pragma once

#include <windows.h>
#include <filesystem>
#include <limits>
#include <string>
#include <vector>
#include "json.hpp"

namespace output_files
{
	namespace fs = std::filesystem;
	using json = nlohmann::json;

	struct record
	{
		fs::path path;
		std::string identity;
	};

	using list = std::vector<record>;

	// Opening the reparse point itself prevents a replacement link from
	// authorizing operations on its target. A name alone never authorizes removal.
	inline std::string identify(const fs::path &path)
	{
		if(!path.is_absolute() || path.native().find(L'\0') != std::wstring::npos) return {};
		HANDLE file = CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES,
			FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
			FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
		if(file == INVALID_HANDLE_VALUE) return {};
		BY_HANDLE_FILE_INFORMATION info {};
		const bool valid = GetFileInformationByHandle(file, &info) && GetFileType(file) == FILE_TYPE_DISK;
		CloseHandle(file);
		if(!valid || (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ||
			!(info.nFileSizeHigh || info.nFileSizeLow) || !(info.nFileIndexHigh || info.nFileIndexLow))
			return {};

		std::string key;
		for(auto value : {info.dwVolumeSerialNumber, info.nFileIndexHigh, info.nFileIndexLow,
			info.ftCreationTime.dwHighDateTime, info.ftCreationTime.dwLowDateTime,
			info.ftLastWriteTime.dwHighDateTime, info.ftLastWriteTime.dwLowDateTime,
			info.nFileSizeHigh, info.nFileSizeLow})
			key += std::to_string(value) + "/";
		return key;
	}

	inline bool unchanged(const record &file)
	{
		return !file.identity.empty() && file.identity == identify(file.path);
	}

	inline void to_json(json &j, const record &file)
	{
		const auto utf8 = file.path.u8string();
		j = {{"path", std::string(utf8.begin(), utf8.end())}, {"identity", file.identity}};
	}

	inline void from_json(const json &j, record &file)
	{
		file.path = fs::u8path(j.at("path").get<std::string>());
		file.identity = j.at("identity").get<std::string>();
		if(!file.path.is_absolute() || file.path.native().find(L'\0') != std::wstring::npos)
			throw std::invalid_argument("Invalid recorded output");
	}

	// after_move returns [final media path, [subtitle paths...]]. Subtitle-only
	// jobs use after_video and return one array of required tracks per video.
	struct receipts
	{
		list files;
		size_t count {};
		std::uint64_t bytes {};
		bool valid {true};

		void add(const json &name, bool required)
		{
			if(!name.is_string())
			{
				if(required) valid = false;
				return;
			}
			std::error_code ec;
			auto path = fs::absolute(fs::u8path(name.get<std::string>()), ec).lexically_normal();
			const auto length = !ec && path.native().find(L'\0') == std::wstring::npos &&
				fs::is_regular_file(path, ec) ? fs::file_size(path, ec) : 0;
			if(ec || !length)
			{
				// Embedded tracks may no longer exist as separate files.
				if(required) valid = false;
				return;
			}
			for(const auto &file : files)
				if(file.path == path)
				{
					if(required) valid = false;
					return;
				}
			if(length > (std::numeric_limits<std::uint64_t>::max)() - bytes)
			{
				valid = false;
				return;
			}
			bytes += length;
			files.push_back({path, identify(path)});
		}

		void parse(const std::string &line, bool subtitles_only, bool companion = false)
		{
			auto data = json::parse(line, nullptr, false);
			if(!data.is_array() || data.empty() || (!subtitles_only && data.size() != (companion ? 3 : 2)))
			{
				valid = false;
				return;
			}
			if(!subtitles_only) add(data[0], true);
			if(companion && !subtitles_only) add(data[2], true);
			const auto &tracks = subtitles_only ? data : data[1];
			if(tracks.is_array())
				for(const auto &track : tracks) add(track, subtitles_only);
			++count;
		}
	};
}
