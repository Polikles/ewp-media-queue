#pragma once

#include <windows.h>
#include <atomic>
#include <filesystem>
#include <map>
#include <vector>

namespace tool_replacement
{
	namespace fs = std::filesystem;
	struct recovery_needed {};

	// The caller owns a fresh staging directory on the destination volume.
	// Keep it for manual recovery if Windows also refuses a rollback.
	inline bool install(const std::map<fs::path, fs::path> &expected, const fs::path &target,
		const fs::path &dir, const std::atomic<bool> &cancel, bool &keep)
	{
		struct replacement
		{
			fs::path source, destination, backup;
			bool existed {};
		};
		std::vector<replacement> plan;
		auto backup_dir = dir / L"previous";
		if(!CreateDirectoryW(backup_dir.c_str(), nullptr)) return false;
		for(const auto &[name, file] : expected)
		{
			if(file.empty() || cancel) return false;
			auto &entry = plan.emplace_back(replacement {file, target / name, backup_dir / name});
			const auto attributes = GetFileAttributesW(entry.destination.c_str());
			if(attributes == INVALID_FILE_ATTRIBUTES)
			{
				if(GetLastError() != ERROR_FILE_NOT_FOUND) return false;
				continue;
			}
			if(attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_READONLY))
				return false;
			// A running CLI job may hold any member of the toolset open.
			HANDLE test = CreateFileW(entry.destination.c_str(), DELETE,
				FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
				OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
			if(test == INVALID_HANDLE_VALUE) return false;
			CloseHandle(test);
			entry.existed = true;
			if(!CreateHardLinkW(entry.backup.c_str(), entry.destination.c_str(), nullptr) &&
				!CopyFileW(entry.destination.c_str(), entry.backup.c_str(), TRUE)) return false;
		}

		// Complete the set once replacement begins. If a later move fails,
		// put previous files back and remove only newly installed members.
		if(cancel) return false;
		for(size_t i = 0; i < plan.size(); ++i)
		{
			const auto &item = plan[i];
			const DWORD flags = MOVEFILE_WRITE_THROUGH | (item.existed ? MOVEFILE_REPLACE_EXISTING : 0);
			if(MoveFileExW(item.source.c_str(), item.destination.c_str(), flags)) continue;
			while(i)
			{
				const auto &prior = plan[--i];
				const auto restored = prior.existed
					? MoveFileExW(prior.backup.c_str(), prior.destination.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)
					: MoveFileExW(prior.destination.c_str(), prior.source.c_str(), MOVEFILE_WRITE_THROUGH);
				if(!restored) keep = true;
			}
			if(keep) throw recovery_needed {};
			return false;
		}
		return true;
	}
}
