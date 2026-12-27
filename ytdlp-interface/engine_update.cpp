#include "engine_update.hpp"
#include "output_files.hpp"
#include <winhttp.h>
#include <bcrypt.h>
#include <memory>
#include <fstream>
#include <stdexcept>

#pragma comment(lib, "bcrypt.lib")

namespace engine
{
	namespace
	{
		using internet = std::unique_ptr<void, decltype(&WinHttpCloseHandle)>;
		using handle = std::unique_ptr<void, decltype(&CloseHandle)>;

		std::string fetch(const wchar_t *host, const std::string &path, unsigned maximum, progress *work = nullptr,
			const std::function<bool(unsigned)> &received = {})
		{
			internet session {WinHttpOpen(L"EwP-Media-Queue", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
				WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0), WinHttpCloseHandle};
			if(!session || !WinHttpSetTimeouts(session.get(), 6000, 10000, 10000, 20000))
				throw std::runtime_error("Cannot initialize the HTTPS connection.");
			internet connection {WinHttpConnect(session.get(), host, INTERNET_DEFAULT_HTTPS_PORT, 0), WinHttpCloseHandle};
			if(!connection) throw std::runtime_error("Cannot connect to GitHub.");
			const std::wstring route(path.begin(), path.end());
			internet request {WinHttpOpenRequest(connection.get(), L"GET", route.c_str(), nullptr,
				WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE), WinHttpCloseHandle};
			DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP;
			if(!request || !WinHttpSetOption(request.get(), WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof(policy)) ||
				!WinHttpSendRequest(request.get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0,
					WINHTTP_NO_REQUEST_DATA, 0, 0, 0) || !WinHttpReceiveResponse(request.get(), nullptr))
				throw std::runtime_error("GitHub request failed. Check your connection.");
			DWORD status {}, length = sizeof(status);
			if(!WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
				WINHTTP_HEADER_NAME_BY_INDEX, &status, &length, WINHTTP_NO_HEADER_INDEX) || status != 200)
				throw std::runtime_error("GitHub returned HTTP " + std::to_string(status) + ". Try again later.");
			std::string body;
			char buffer[65536];
			for(;;)
			{
				if(work && work->cancel) throw std::runtime_error("Update cancelled.");
				DWORD count {};
				if(!WinHttpReadData(request.get(), buffer, sizeof(buffer), &count))
					throw std::runtime_error("GitHub transfer interrupted.");
				if(!count) return body;
				if(body.size() + count > maximum) throw std::runtime_error("Unexpected download size.");
				if(received && !received(count)) throw std::runtime_error("Update cancelled.");
				body.append(buffer, count);
				if(work) work->bytes = static_cast<unsigned>(body.size());
			}
		}

		std::string probe(const fs::path &file)
		{
			SECURITY_ATTRIBUTES attributes {sizeof(attributes), nullptr, TRUE};
			HANDLE reader {}, writer {};
			if(!CreatePipe(&reader, &writer, &attributes, 0)) return {};
			handle read {reader, CloseHandle}, write {writer, CloseHandle};
			if(!SetHandleInformation(reader, HANDLE_FLAG_INHERIT, 0)) return {};
			STARTUPINFOW startup {sizeof(startup)};
			startup.dwFlags = STARTF_USESTDHANDLES;
			startup.hStdError = startup.hStdOutput = writer;
			PROCESS_INFORMATION process {};
			auto cmd = L"\"" + file.wstring() + L"\" --ignore-config --no-plugin-dirs --version";
			if(!CreateProcessW(file.c_str(), cmd.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW,
				nullptr, file.parent_path().c_str(), &startup, &process)) return {};
			handle child {process.hProcess, CloseHandle}, thread {process.hThread, CloseHandle};
			write.reset();
			if(WaitForSingleObject(child.get(), 20000) != WAIT_OBJECT_0)
			{
				TerminateProcess(child.get(), 1);
				return {};
			}
			DWORD code {}, count {};
			char bytes[256];
			if(!GetExitCodeProcess(child.get(), &code) || code || !PeekNamedPipe(reader, nullptr, 0, nullptr, &count, nullptr) ||
				!count || count > sizeof(bytes) || !ReadFile(reader, bytes, count, &count, nullptr)) return {};
			std::string text(bytes, count);
			while(!text.empty() && (text.back() == '\r' || text.back() == '\n')) text.pop_back();
			return parse(text) ? text : "";
		}

		bool matches(std::string &data, const release &asset)
		{
			if(data.size() != asset.bytes) return false;
			BCRYPT_ALG_HANDLE alg {};
			if(BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) return false;
			unsigned char digest[32];
			auto code = BCryptHash(alg, nullptr, 0, reinterpret_cast<PUCHAR>(data.data()), asset.bytes,
				digest, sizeof(digest));
			BCryptCloseAlgorithmProvider(alg, 0);
			if(code < 0) return false;
			constexpr char hex[] = "0123456789abcdef";
			std::string actual;
			for(unsigned char b : digest)
			{
				actual += hex[b >> 4];
				actual += hex[b & 15];
			}
			return actual == asset.sha256;
		}

		// Only the freshly created directory and its one file belong to us.
		struct staging
		{
			fs::path directory, file;
			explicit staging(const fs::path &target) :
				directory {target.parent_path() / (L".yt-dlp-update-" + std::to_wstring(GetCurrentProcessId()) +
					L"-" + std::to_wstring(GetTickCount64()))}, file {directory / target.filename()}
			{
				if(!CreateDirectoryW(directory.c_str(), nullptr))
					throw std::runtime_error("Cannot stage an update in the yt-dlp folder.");
			}
			~staging()
			{
				DeleteFileW(file.c_str());
				RemoveDirectoryW(directory.c_str());
			}
		};
	}

	bool stage_archive(const release &asset, const fs::path &path, const std::function<bool(unsigned)> &received)
	{
		try
		{
			auto data = fetch(L"github.com", asset.path, asset.bytes, nullptr, received);
			if(data.size() != asset.bytes) return false;
			std::ofstream out(path, std::ios::binary);
			out.write(data.data(), data.size());
			out.close();
			if(!out) return false;
			std::ifstream in(path, std::ios::binary);
			return in.read(data.data(), asset.bytes) && in.peek() == std::char_traits<char>::eof() &&
				!in.bad() && matches(data, asset);
		}
		catch(const std::exception &) { return false; }
	}

	status check(fs::path target, bool nightly, bool online)
	{
		status result {target, nightly};
		std::error_code ec;
		result.missing = !fs::exists(target, ec);
		if(ec) result.error = "Cannot access the configured engine.";
		else if(!result.missing)
		{
			result.identity = output_files::identify(target);
			result.installed = probe(target);
			if(result.installed.empty()) result.error = "Cannot read the installed version.";
			else if(result.identity.empty()) result.error = "Select a regular executable to update.";
		}
		if(!online || !result.error.empty()) return result;
		if(target.filename() != "yt-dlp.exe")
		{
			result.error = "This executable requires manual updates.";
			return result;
		}
		try
		{
			auto data = fetch(L"api.github.com", "/repos/" + repo(nightly) + "/releases/latest", 4 * 1024 * 1024);
			result.latest = read_release(data, nightly, "yt-dlp.exe");
			if(!result.latest) result.error = "No verifiable yt-dlp.exe in the release.";
		}
		catch(const std::runtime_error &e) { result.error = e.what(); }
		return result;
	}

	std::string install(const status &checked, progress &work)
	{
		if(!checked.available()) return "Check for a newer version first.";
		const auto &asset = *checked.latest;
		const auto &target = checked.target;
		try
		{
			staging stage {target};
			auto bytes = fetch(L"github.com", asset.path, asset.bytes, &work);
			if(bytes.size() != asset.bytes) return "Incomplete download.";
			handle file {CreateFileW(stage.file.c_str(), GENERIC_WRITE, 0, nullptr,
				CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr), CloseHandle};
			DWORD size {};
			if(file.get() == INVALID_HANDLE_VALUE)
			{
				file.release();
				return "Cannot create the staged executable.";
			}
			if(!WriteFile(file.get(), bytes.data(), asset.bytes, &size, nullptr) ||
				size != asset.bytes || !FlushFileBuffers(file.get())) return "Cannot write the staged executable.";
			file.reset();
			file.reset(CreateFileW(stage.file.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
				OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
			if(file.get() == INVALID_HANDLE_VALUE)
			{
				file.release();
				return "Cannot read the staged executable.";
			}
			LARGE_INTEGER length {};
			if(!GetFileSizeEx(file.get(), &length) || length.QuadPart != asset.bytes ||
				!ReadFile(file.get(), bytes.data(), asset.bytes, &size, nullptr) || size != asset.bytes ||
				!matches(bytes, asset)) return "SHA-256 verification failed.";
			if(work.cancel) return "Update cancelled.";
			if(probe(stage.file) != asset.tag) return "The new executable failed its version check.";
			if(!checked.missing && output_files::identify(target) != checked.identity)
				return "The installed executable changed. Check again.";
			if(work.cancel) return "Update cancelled.";
			file.reset();
			DWORD flags = MOVEFILE_WRITE_THROUGH;
			if(!checked.missing) flags |= MOVEFILE_REPLACE_EXISTING;
			if(!MoveFileExW(stage.file.c_str(), target.c_str(), flags))
				return "Cannot replace yt-dlp. Close any CLI jobs and retry.";
			return {};
		}
		catch(const std::runtime_error &e) { return e.what(); }
	}
}
