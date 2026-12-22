#include "../ytdlp-interface/diagnostics.hpp"
#include <cassert>

int main()
{
	using diagnostics::classify;
	assert(classify("ERROR: Unsupported URL: https://example.org").code == "unsupported_url");
	assert(classify("ERROR: [youtube] id: Video unavailable").code == "unavailable");
	assert(classify("ERROR: Video unavailable. Sign in to confirm your age").code == "sign_in_required");
	assert(classify("ERROR: [youtube] Private video. Sign in if you have access").code == "sign_in_required");
	assert(classify("ERROR: [generic] HTTP Error 401: Unauthorized").code == "sign_in_required");
	assert(classify("ERROR: [generic] HTTP Error 403: Forbidden").code == "access_denied");
	assert(classify("ERROR: [youtube] This video is not available in your country").code == "access_denied");
	assert(classify("ERROR: HTTP Error 404: Not Found").code == "unavailable");
	assert(classify("ERROR: HTTP Error 410: Gone").code == "unavailable");
	assert(classify("ERROR: Unable to download subtitles: HTTP Error 429: Too Many Requests").code == "rate_limited");
	assert(classify("WARNING: Sign in\nERROR: HTTP Error 404\r\n").code == "unavailable");
	assert(classify("ERROR: HTTP Error 429\nERROR: unable to extract metadata").code == "engine_error");
	assert(classify("ERROR: Requested format is not available").code == "engine_error");
	assert(classify("ERROR: unknown cause\nSee https://example.org/404").code == "engine_error");
	assert(classify("WARNING: Sign in").code == "engine_error");
	assert(classify("").code == "engine_error");
}
