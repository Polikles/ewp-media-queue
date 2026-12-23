#include <windows.h>
#include "../../ytdlp-interface/desktop_shortcut.hpp"
#include <iostream>

namespace fs = std::filesystem;
using desktop_shortcut::result;

bool check(const fs::path &directory, const fs::path &exe)
{
	if(!fs::create_directory(directory)) return false;
	const auto shortcut = directory / desktop_shortcut::name;
	if(desktop_shortcut::create({}, exe) != result::failed ||
		desktop_shortcut::create(directory, directory / L"missing.exe") != result::failed ||
		desktop_shortcut::create(directory, exe) != result::created)
		return false;

	// Try to redirect the link to this test process. It must still point to the GUI.
	wchar_t self[4096] {};
	if(!GetModuleFileNameW(nullptr, self, 4096)) return false;
	if(desktop_shortcut::create(directory, self) != result::exists)
		return false;
	CComPtr<IShellLinkW> link;
	if(FAILED(link.CoCreateInstance(CLSID_ShellLink))) return false;
	CComQIPtr<IPersistFile> file(link);
	wchar_t path[4096] {}, folder[4096] {}, icon[4096] {}, args[4096] {};
	int index = -1;
	return file && SUCCEEDED(file->Load(shortcut.c_str(), STGM_READ)) &&
		SUCCEEDED(link->GetPath(path, 4096, nullptr, SLGP_RAWPATH)) && fs::equivalent(path, exe) &&
		SUCCEEDED(link->GetWorkingDirectory(folder, 4096)) && fs::equivalent(folder, exe.parent_path()) &&
		SUCCEEDED(link->GetIconLocation(icon, 4096, &index)) && index == 0 && fs::equivalent(icon, exe) &&
		SUCCEEDED(link->GetArguments(args, 4096)) && !*args &&
		std::distance(fs::directory_iterator(directory), fs::directory_iterator()) == 1;
}

int wmain(int argc, wchar_t **argv)
{
	if(argc != 3 || FAILED(OleInitialize(nullptr))) return 2;
	const bool ok = check(fs::absolute(argv[1]), fs::absolute(argv[2]));
	OleUninitialize();
	std::cout << (ok ? "Shortcut checks passed" : "Shortcut checks failed") << '\n';
	return ok ? 0 : 1;
}
