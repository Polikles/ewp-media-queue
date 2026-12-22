#pragma once

#include <optional>
#include <string>
#include <vector>

namespace queue_export
{
	enum class scope { unfinished, selected, all };

	struct row
	{
		std::string url;
		bool selected, completed, skipped;
	};

	// Preserve the queue order, including repeated URLs if present. A broken
	// record must never insert another line or silently shorten the export.
	inline std::optional<std::string> batch(const std::vector<row> &rows, scope which)
	{
		std::string text;
		for(const auto &item : rows)
		{
			if(which == scope::selected && !item.selected) continue;
			if(which == scope::unfinished && (item.completed || item.skipped)) continue;
			if(item.url.empty() || item.url.find_first_of("\r\n\0", 0, 3) != std::string::npos)
				return std::nullopt;
			text += item.url + "\r\n";
		}
		return text;
	}
}
