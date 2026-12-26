#pragma once

#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

// A projection only. Never sort the scheduler, playlist or export rows for display.
namespace queue_view
{
	// Row offsets stay independent of display pixels and DPI.
	struct scrollbar
	{
		size_t offset {}, last {}, page {1};
		int length {}, thumb {}, grip {-1};
		bool hover {};

		void layout(size_t count, size_t visible, int pixels, int minimum)
		{
			page = std::max<size_t>(1, visible);
			last = count > page ? count - page : 0;
			offset = std::min(offset, last);
			length = std::max(1, pixels);
			thumb = last ? std::min(length, std::max(minimum, int(length * page / count))) : length;
		}
		int top() const
		{
			return last ? int(((length - thumb) * offset + last/2) / last) : 0;
		}
		size_t at(int pixel) const
		{
			const int travel = length - thumb;
			if(!travel) return offset;
			return (std::clamp(pixel, 0, travel) * last + travel/2) / travel;
		}
	};

	struct row
	{
		std::wstring key, folder;
		std::string title, status, output, size;
		std::optional<std::uint64_t> bytes;
		bool selected {}, included {}, editable {};
		std::string format {};
		bool operator==(const row &) const = default;
	};

	struct estimate
	{
		std::uint64_t bytes {};
		unsigned unknown {};
		void add(const row &r)
		{
			if(!r.included) return;
			if(r.bytes && *r.bytes <= (std::numeric_limits<std::uint64_t>::max)() - bytes)
				bytes += *r.bytes;
			else ++unknown;
		}
	};

	struct line
	{
		size_t index;
		bool heading {false};
		size_t count {}, selected {};
		estimate subtotal {};
	};

	using folders = std::set<std::wstring>;
	inline std::vector<line> project(const std::vector<row> &rows, bool grouped, const folders &collapsed)
	{
		std::vector<line> lines;
		if(!grouped)
		{
			for(size_t i = 0; i < rows.size(); ++i) lines.push_back({i});
			return lines;
		}

		std::map<std::wstring, size_t> by_folder;
		std::vector<std::vector<size_t>> groups;
		for(size_t i = 0; i < rows.size(); ++i)
		{
			const auto [it, added] = by_folder.try_emplace(rows[i].folder, groups.size());
			if(added) groups.emplace_back();
			groups[it->second].push_back(i);
		}
		for(const auto &group : groups)
		{
			line header {group.front(), true, group.size()};
			for(auto i : group)
			{
				header.subtotal.add(rows[i]);
				header.selected += rows[i].selected;
			}
			lines.push_back(header);
			if(!collapsed.contains(rows[group.front()].folder))
				for(auto i : group) lines.push_back({i});
		}
		return lines;
	}

	// A missing field keeps each row's own value, including exact stream choices.
	struct changes
	{
		std::optional<unsigned> mode, height, container;
		std::optional<std::wstring> folder;
		bool empty() const { return !mode && !height && !container && !folder; }
		template<class Job>
		void apply(Job &job) const
		{
			if(folder) job.outpath = *folder;
			if(mode) job.mode = static_cast<decltype(job.mode)>(*mode);
			if(height) job.max_height = *height;
			if(container) job.container = *container;
			if(mode || height) job.use_strfmt = false;
		}
	};
}
