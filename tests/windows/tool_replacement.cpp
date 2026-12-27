// Compile as a Windows test in WSL. Run only on an isolated local volume.
#include "../../ytdlp-interface/tool_replacement.hpp"
#include <cassert>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

int wmain()
{
	const auto dir = fs::temp_directory_path() / ("ewp-replace-test-" + std::to_string(GetCurrentProcessId()));
	if(!fs::create_directory(dir)) return 2;
	struct cleanup
	{
		fs::path dir;
		~cleanup() { std::error_code ec; fs::remove_all(dir, ec); }
	} remove {dir};
	const auto first = dir / "ffmpeg.exe", last = dir / "ffprobe.exe";
	std::ofstream(first) << "old";
	std::ofstream(last) << "original";
	std::atomic_bool cancel {false};

	for(const std::string mode : {"cancel", "locked", "rollback", "success"})
	{
		const auto stage = dir / mode;
		assert(fs::create_directory(stage));
		std::map<fs::path, fs::path> plan;
		for(const auto *name : {"ffmpeg.exe", "ffplay.exe", "ffprobe.exe"})
		{
			plan[name] = stage / name;
			if(mode != "rollback" || plan[name].filename() != last.filename())
				std::ofstream(plan[name]) << "new";
		}
		HANDLE lock = INVALID_HANDLE_VALUE;
		if(mode == "locked")
		{
			lock = CreateFileW(last.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
			assert(lock != INVALID_HANDLE_VALUE);
		}
		cancel = mode == "cancel";
		bool keep = false;
		const bool ok = tool_replacement::install(plan, dir, stage, cancel, keep);
		if(lock != INVALID_HANDLE_VALUE) CloseHandle(lock);
		assert(!keep && ok == (mode == "success"));
		std::string a, b;
		std::ifstream(first) >> a;
		std::ifstream(last) >> b;
		assert(a == (ok ? "new" : "old") && b == (ok ? "new" : "original"));
		assert(fs::exists(dir / "ffplay.exe") == ok);
		if(mode == "rollback")
			assert(fs::exists(stage / "ffplay.exe") && !fs::exists(stage / "ffmpeg.exe"));
		std::cout << mode << " passed\n";
	}
}
