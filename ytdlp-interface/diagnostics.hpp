#pragma once

#include <string>
#include <string_view>

namespace diagnostics
{
	struct failure
	{
		std::string_view code;
		const char *hint;
	};

	inline constexpr failure unknown {"engine_error", "yt-dlp failed. See output for details."};

	// Only interpret a final engine error, never a successful media title or
	// an earlier warning. Keep the original diagnostic available to the user.
	inline failure classify(std::string_view output)
	{
		const auto start = output.rfind("ERROR:");
		if(start == output.npos) return unknown;
		output.remove_prefix(start + 6);
		std::string line {output.substr(0, output.find_first_of("\r\n"))};
		for(auto &c : line)
			if(c >= 'A' && c <= 'Z') c += 'a' - 'A';
		auto has = [&](std::string_view term) { return line.find(term) != line.npos; };
		if(has("http error 429") || has("too many requests") || has("rate limit exceeded"))
			return {"rate_limited", "Rate limited. Wait before retrying."};
		if(has("http error 401") || has("sign in") || has("log in") || has("login required") ||
			has("requires authentication") || has("authentication required") || has("requires login"))
			return {"sign_in_required", "Sign-in required. Check account access."};
		if(has("http error 403") || has("access denied") || has("private video") ||
			has("members-only") || has("not available in your country"))
			return {"access_denied", "Access denied. Check permission for this link."};
		if(has("http error 404") || has("http error 410") || has("video unavailable") ||
			has("video is unavailable") || has("video has been removed") || has("video has been deleted"))
			return {"unavailable", "Unavailable. Check the link or source."};
		if(has("unsupported url") || has("not a valid url") || has("invalid url"))
			return {"unsupported_url", "Unsupported URL. Check the media link."};
		return unknown;
	}
}
