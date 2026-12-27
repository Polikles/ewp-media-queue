// Standalone Windows console entry point. Never opens or mutates a GUI queue.
#define NOMINMAX
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <algorithm>
#include <climits>
#include <iterator>
#include <thread>
#include "diagnostics.hpp"
#include "playlists.hpp"
#include "version.h"
#include "queue_storage.hpp"

namespace fs = std::filesystem;
using nlohmann::json;

namespace
{
	struct options
	{
		std::wstring url, mode = L"video";
		fs::path batch, folder, completed;
		bool plan {}, skip_duplicates {};
	};

	void usage()
	{
		std::cout << "EwP Media Queue " YTDLP_INTERFACE_VERSION " - download one item or a batch\n\n"
			"Usage:\n"
			"  ewp-fetch URL [options] (--output-dir DIR | --plan)\n"
			"  ewp-fetch --batch-file FILE [options] (--output-dir DIR | --plan)\n"
			"  ewp-fetch --help | -h | --version\n\n"
			"Options:\n"
			"  --batch-file FILE      UTF-8 URL list. Blank and # comment lines are ignored.\n"
			"                         Use one URL per line or separate with comma and space.\n"
			"  --output-dir DIR       Required for downloads. Creates missing folders.\n"
			"  --mode MODE            video (default), wav, mp3 or original (MP3 fallback).\n"
			"  --plan                 Validate locally without network access or file writes.\n"
			"  --skip-duplicates      Skip later occurrences of exact URLs in this batch.\n"
			"  --completed-file FILE  Skip exact URLs listed here. Append successful URLs.\n"
			"                         Use a separate TXT file per mode and output folder.\n"
			"  -h, --help             Show this help and exit.\n"
			"  --version              Show the application version and exit.\n\n"
			"Examples:\n"
			"  ewp-fetch \"https://example.org/lesson.mp4\" --output-dir .\\video\n"
			"  ewp-fetch --batch-file queue.txt --plan --skip-duplicates --completed-file done.txt\n"
			"  ewp-fetch --batch-file queue.txt --mode wav --output-dir .\\audio --completed-file done.txt\n\n"
			"Use individual links. Choose playlist entries in the GUI and export TXT.\n"
			"Invalid links stop the batch. Duplicates also stop it unless --skip-duplicates is set.\n"
			"Results: JSON Lines on stdout (planned, skipped, completed or failed).\n"
			"Only completed results are ready for handoff. Keep URLs and paths private.\n"
			"Diagnostics go to stderr. See docs/cli.md for the full contract.\n"
			"Exit: 0 success, 1 item failure, 2 invalid input, setup or reporting error.\n";
	}

	std::wstring wide(const std::string &text)
	{
		if(text.empty()) return {};
		if(text.size() > INT_MAX || text.find('\0') != text.npos)
			throw std::runtime_error("Expected UTF-8 text without NUL bytes.");
		auto size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), int(text.size()), nullptr, 0);
		std::wstring converted(size, L'\0');
		if(!size || !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), int(text.size()), converted.data(), size))
			throw std::runtime_error("Invalid UTF-8 text.");
		return converted;
	}

	std::string utf8(const std::wstring &text)
	{
		if(text.empty()) return {};
		auto size = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), int(text.size()), nullptr, 0, nullptr, nullptr);
		std::string result(size, '\0');
		if(!size || !WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), int(text.size()), result.data(), size, nullptr, nullptr))
			throw std::runtime_error("Invalid Unicode text.");
		return result;
	}

	options arguments(int argc, wchar_t **argv)
	{
		options opt;
		std::unordered_set<std::wstring> seen;
		for(int i = 1; i < argc; ++i)
		{
			std::wstring flag = argv[i];
			if(!flag.starts_with(L"-"))
			{
				if(!opt.url.empty() || !intake::valid_url(flag))
					throw std::runtime_error("Expected one HTTP(S) URL. Use --batch-file for multiple links.");
				opt.url = flag;
				continue;
			}
			if(!seen.insert(flag).second) throw std::runtime_error("Repeated option.");
			if(flag == L"--skip-duplicates") { opt.skip_duplicates = true; continue; }
			if(flag == L"--plan") { opt.plan = true; continue; }
			if(++i == argc || !*argv[i] || std::wstring_view(argv[i]) == L"-h" || std::wstring_view(argv[i]).starts_with(L"--"))
				throw std::runtime_error("Unknown option or missing value. See --help.");
			if(flag == L"--mode") opt.mode = argv[i];
			else if(flag == L"--batch-file") opt.batch = fs::absolute(argv[i]);
			else if(flag == L"--output-dir") opt.folder = fs::absolute(argv[i]);
			else if(flag == L"--completed-file") opt.completed = fs::absolute(argv[i]);
			else throw std::runtime_error("Unknown option. See --help.");
		}
		if(opt.url.empty() == opt.batch.empty()) throw std::runtime_error("Specify one URL or --batch-file.");
		if(!opt.plan && opt.folder.empty()) throw std::runtime_error("Specify --output-dir or use --plan.");
		if(opt.mode != L"video" && opt.mode != L"wav" && opt.mode != L"mp3" && opt.mode != L"original")
			throw std::runtime_error("Unknown mode. See --help.");
		if(!opt.completed.empty() && (!fs::is_directory(opt.completed.parent_path()) ||
			(fs::exists(opt.completed) && (!fs::is_regular_file(opt.completed) ||
				(!opt.batch.empty() && fs::equivalent(opt.completed, opt.batch))))))
			throw std::runtime_error("Choose a separate success list in an existing folder.");
		return opt;
	}

	std::wstring read_file(const fs::path &path)
	{
		std::ifstream file(path, std::ios::binary);
		if(!file) throw std::runtime_error("Cannot open the URL list.");
		std::string bytes {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
		if(file.bad()) throw std::runtime_error("Cannot read the URL list.");
		return wide(bytes);
	}

	std::vector<std::wstring> inputs(const std::wstring &body, bool skip_duplicates = false)
	{
		auto list = intake::parse(body, [](const auto &) { return false; },
			[](const wchar_t *text) { return text; }, skip_duplicates ? intake::duplicates::keep : intake::duplicates::reject);
		for(const auto &message : list.issues) std::cerr << utf8(message) << '\n';
		if(!list.issues.empty()) throw std::runtime_error("Fix the list before starting a batch.");
		for(const auto &url : list.urls)
		{
			const auto yt = playlists::youtube(url);
			if(!yt.list_id.empty() && yt.video_id.empty())
				throw std::runtime_error("Select playlist entries in the GUI and export individual URLs first.");
		}
		return list.urls;
	}

	// Quote a single Windows CRT argument. No command interpreter or shell expansion.
	std::wstring quote(const std::wstring &value)
	{
		std::wstring out = L"\"";
		size_t slashes = 0;
		for(wchar_t c : value)
		{
			if(c == L'\\') { ++slashes; continue; }
			if(c == L'"') out.append(slashes + 1, L'\\');
			out.append(slashes, L'\\');
			out += c;
			slashes = 0;
		}
		out.append(2 * slashes, L'\\');
		return out + L'"';
	}

	using handle = std::unique_ptr<void, decltype(&CloseHandle)>;

	DWORD run(const fs::path &engine, const std::vector<std::wstring> &args, std::string &receipt, std::string &errors)
	{
		auto command = quote(engine.wstring());
		for(const auto &arg : args) command += L" " + quote(arg);
		SECURITY_ATTRIBUTES attrs {sizeof(attrs), nullptr, TRUE};
		HANDLE reader {}, writer {};
		if(!CreatePipe(&reader, &writer, &attrs, 0)) throw std::runtime_error("Cannot open engine pipe.");
		handle read {reader, CloseHandle}, write {writer, CloseHandle};
		if(!SetHandleInformation(reader, HANDLE_FLAG_INHERIT, 0))
			throw std::runtime_error("Cannot isolate engine pipe.");
		HANDLE error_reader {}, error_writer {};
		if(!CreatePipe(&error_reader, &error_writer, &attrs, 0))
			throw std::runtime_error("Cannot open diagnostics pipe.");
		handle error_read {error_reader, CloseHandle}, error_write {error_writer, CloseHandle};
		if(!SetHandleInformation(error_reader, HANDLE_FLAG_INHERIT, 0))
			throw std::runtime_error("Cannot isolate diagnostics pipe.");
		STARTUPINFOW start {sizeof(start)};
		start.dwFlags = STARTF_USESTDHANDLES;
		start.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
		start.hStdOutput = writer;
		start.hStdError = error_writer;
		PROCESS_INFORMATION process {};
		if(!CreateProcessW(engine.c_str(), command.data(), nullptr, nullptr, TRUE, 0,
			nullptr, engine.parent_path().c_str(), &start, &process))
			throw std::runtime_error("Cannot start yt-dlp.exe.");
		handle child {process.hProcess, CloseHandle}, thread {process.hThread, CloseHandle};
		write.reset();
		error_write.reset();
		// Drain both pipes concurrently. Forward diagnostics unchanged and retain
		// only a bounded tail for classification, separate from the JSON receipt.
		std::jthread diagnostics_reader {[&errors, error_reader]
		{
			char data[4096];
			DWORD length {};
			constexpr size_t limit = 16 * 1024;
			while(ReadFile(error_reader, data, sizeof(data), &length, nullptr) && length)
			{
				DWORD sent {};
				WriteFile(GetStdHandle(STD_ERROR_HANDLE), data, length, &sent, nullptr);
				errors.append(data, length);
				if(errors.size() > limit) errors.erase(0, errors.size() - limit);
			}
		}};
		char buffer[4096];
		DWORD count {}, code {};
		bool overflow = false;
		while(ReadFile(reader, buffer, sizeof(buffer), &count, nullptr) && count)
		{
			if(receipt.size() + count > 1024 * 1024) overflow = true;
			else receipt.append(buffer, count);
		}
		if(WaitForSingleObject(child.get(), INFINITE) != WAIT_OBJECT_0 || !GetExitCodeProcess(child.get(), &code))
			throw std::runtime_error("Cannot read engine exit code.");
		if(overflow) throw std::runtime_error("Engine receipt too large.");
		return code;
	}

	json fetch(const fs::path &root, const options &opt, const std::wstring &url)
	{
		std::vector<std::wstring> args {
			L"--ignore-config", L"--no-plugin-dirs", L"--no-playlist", L"--no-progress",
			L"--playlist-end", L"1", L"--match-filter", L"!playlist_index",
			L"--no-simulate", L"--no-overwrites", L"--encoding", L"utf-8",
			L"--ffmpeg-location", root.wstring(), L"--js-runtimes", L"deno:" + (root / "deno.exe").wstring(),
			L"--print", L"after_move:%(filepath)j", L"--paths", opt.folder.wstring(),
			L"--output", L"%(extractor_key)s-%(id).80s-" + wide(queue_storage::key(utf8(url))) + L"." + opt.mode + L".%(ext)s"
		};
		if(opt.mode == L"original")
			args.insert(args.end(), {L"--plugin-dirs", (root / "queue-tools").wstring(),
				L"-f", L"ba/b", L"--use-postprocessor", L"QueueOriginalAudio"});
		else if(opt.mode != L"video")
			args.insert(args.end(), {L"-f", L"ba/b", L"--extract-audio", L"--audio-format", opt.mode});
		args.insert(args.end(), {L"--", url});

		std::string output, errors;
		auto code = run(root / "yt-dlp.exe", args, output, errors);
		json record {{"engine_exit", code}, {"status", "failed"}};
		if(code != 0)
		{
			record["error_kind"] = std::string(diagnostics::classify(errors).code);
			return record;
		}
		auto path = json::parse(output, nullptr, false);
		if(!path.is_string() || !fs::is_regular_file(wide(path.get<std::string>())))
			throw std::runtime_error("Expected one final media file. Use individual video URLs.");
		record["path"] = path;
		record["status"] = "completed";
		return record;
	}
}

int wmain(int argc, wchar_t **argv)
{
	try
	{
		if(argc == 2 && (std::wstring_view(argv[1]) == L"--help" || std::wstring_view(argv[1]) == L"-h")) { usage(); return 0; }
		if(argc == 2 && std::wstring_view(argv[1]) == L"--version")
		{
			std::cout << YTDLP_INTERFACE_VERSION << '\n';
			return 0;
		}
		const auto opt = arguments(argc, argv);
		const auto urls = inputs(opt.batch.empty() ? opt.url : read_file(opt.batch), opt.skip_duplicates);
		if(urls.empty()) return 0;
		std::unordered_set<std::wstring> completed;
		bool separator = false;
		if(!opt.completed.empty() && fs::exists(opt.completed))
		{
			auto saved = read_file(opt.completed);
			separator = !saved.empty() && saved.back() != L'\r' && saved.back() != L'\n';
			for(auto &item : inputs(saved)) completed.insert(std::move(item));
		}
		std::ofstream journal;
		std::wstring name(32768, L'\0');
		const auto size = GetModuleFileNameW(nullptr, name.data(), DWORD(name.size()));
		if(!size || size >= name.size()) throw std::runtime_error("Cannot locate executable.");
		name.resize(size);
		const auto root = fs::path(name).parent_path();
		if(!opt.plan)
		{
			if(!fs::is_regular_file(root / "yt-dlp.exe"))
				throw std::runtime_error("Place yt-dlp.exe beside ewp-fetch.exe.");
			if(!opt.completed.empty())
			{
				journal.open(opt.completed, std::ios::binary | std::ios::app);
				if(!journal) throw std::runtime_error("Cannot append to the success list.");
			}
			fs::create_directories(opt.folder);
		}
		bool failed = false;
		size_t index = 0;
		std::unordered_set<std::wstring> seen;
		for(const auto &url : urls)
		{
			json result {{"index", ++index}, {"url", utf8(url)}, {"mode", utf8(opt.mode)}, {"status", "planned"}};
			if(opt.skip_duplicates && !seen.insert(url).second)
			{
				result["status"] = "skipped";
				result["reason"] = "duplicate";
			}
			else if(completed.contains(url)) result["status"] = "skipped";
			else if(!opt.plan)
			{
				try
				{
					result.update(fetch(root, opt, url));
					if(result["status"] == "completed" && journal.is_open())
					{
						if(separator) journal << "\r\n";
						separator = false;
						journal << utf8(url) << "\r\n" << std::flush;
						if(!journal) throw std::runtime_error("Cannot record the completed URL.");
					}
				}
				catch(const std::exception &error)
				{
					std::cerr << "Item " << index << ": " << error.what() << '\n';
					result["status"] = "failed";
					result["error_kind"] = "local_error";
				}
				if(result["status"] == "failed") failed = true;
			}
			std::cout << result.dump(-1, ' ', true) << std::endl;
			if(!std::cout) throw std::runtime_error("Cannot write results.");
			if(journal.is_open() && !journal) return 2;
		}
		return failed ? 1 : 0;
	}
	catch(const std::exception &error)
	{
		std::cerr << "ewp-fetch: " << error.what() << '\n';
		return 2;
	}
}
