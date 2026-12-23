#pragma once

#include <filesystem>
#include <atlbase.h>
#include <shlobj.h>

namespace desktop_shortcut
{
	namespace fs = std::filesystem;
	enum class result { created, exists, failed };
	inline constexpr wchar_t name[] = L"EwP Media Queue.lnk";

	// The UI thread initializes OLE. Passing the directory explicitly also lets
	// the Windows regression test work without touching a user's desktop.
	inline result create(const fs::path &directory, const fs::path &exe)
	{
		std::error_code ec;
		if(!directory.is_absolute() || !exe.is_absolute() ||
			!fs::is_regular_file(exe, ec) || !fs::is_directory(directory, ec))
			return result::failed;
		const auto target = directory / name;
		if(GetFileAttributesW(target.c_str()) != INVALID_FILE_ATTRIBUTES)
			return result::exists;

		CComPtr<IShellLinkW> link;
		if(FAILED(link.CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER)) ||
			FAILED(link->SetPath(exe.c_str())) ||
			FAILED(link->SetWorkingDirectory(exe.parent_path().c_str())) ||
			FAILED(link->SetIconLocation(exe.c_str(), 0)) ||
			FAILED(link->SetDescription(L"Open EwP Media Queue")))
			return result::failed;

		// Save to a unique sibling first. MoveFileW never replaces an existing
		// shortcut, even when another process creates it during the save.
		CComQIPtr<IPersistFile> file(link);
		GUID id {};
		wchar_t guid[40] {};
		if(!file || FAILED(CoCreateGuid(&id)) || !StringFromGUID2(id, guid, 40))
			return result::failed;
		const auto stage = directory / (std::wstring(guid) + L".lnk");
		if(FAILED(file->Save(stage.c_str(), FALSE)))
		{
			DeleteFileW(stage.c_str());
			return result::failed;
		}
		if(MoveFileW(stage.c_str(), target.c_str()))
			return result::created;
		const DWORD error = GetLastError();
		DeleteFileW(stage.c_str());
		return error == ERROR_ALREADY_EXISTS || error == ERROR_FILE_EXISTS ? result::exists : result::failed;
	}
}
