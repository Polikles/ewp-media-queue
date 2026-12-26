#pragma once

#include <string>
#include <string_view>

// The language is fixed before creating widgets and starting workers.
// Machine-facing options, preset keys, log output and stored states stay stable.
namespace l10n
{
	inline bool polish = false;
	const char *tr(const char *source);
	const wchar_t *tr(const wchar_t *source);
	std::string status(const std::string &value);
}
