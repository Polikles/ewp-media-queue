#pragma once

#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace disk_space
{
	using bytes = std::uint64_t;
	using amount = std::optional<bytes>;

	struct estimate
	{
		amount output;
		amount temporary;
		bool extras {}; // Unmeasured files such as separate subtitles.
	};

	struct job
	{
		std::string number, title;
		std::wstring folder;
		estimate size;
		bool requested {true}; // Include other active jobs only on a requested volume.
	};

	struct destination
	{
		std::wstring key, label;
		amount available;
	};

	inline bool add(bytes &sum, bytes value)
	{
		const auto limit = (std::numeric_limits<bytes>::max)();
		if(value > limit - sum)
		{
			sum = limit;
			return false;
		}
		sum += value;
		return true;
	}

	struct volume
	{
		destination disk;
		std::vector<job> jobs;
		bytes output {}, temporary {}, required {};
		size_t partial {};
		bool unknown_output {}, unknown_temp {}, overflow {};

		bool warning() const
		{
			return overflow || !disk.available || !*disk.available || required > *disk.available;
		}

		// All outputs can remain on disk together. Only the largest simultaneous
		// work files need space. A zero limit denotes overlapping post-processors.
		void calculate(size_t limit)
		{
			std::vector<bytes> work;
			for(const auto &row : jobs)
			{
				const auto &size = row.size;
				if(!size.output || !size.temporary || size.extras) ++partial;
				if(!size.output || size.extras) unknown_output = true;
				if(!size.temporary) unknown_temp = true;
				if(size.output && !add(output, *size.output)) overflow = true;
				if(size.temporary) work.push_back(*size.temporary);
			}
			std::sort(work.rbegin(), work.rend());
			if(limit && work.size() > limit) work.resize(limit);
			for(auto value : work)
				if(!add(temporary, value)) overflow = true;
			required = output;
			if(!add(required, temporary)) overflow = true;
		}
	};

	using report = std::vector<volume>;

	// Query a folder once per snapshot. Distinct directories can share both a
	// physical volume and its space budget. Never add their free byte counts.
	template<class Probe>
	report summarize(const std::vector<job> &rows, size_t limit, Probe probe)
	{
		std::map<std::wstring, destination> paths;
		std::map<std::wstring, volume> volumes;
		for(const auto &row : rows)
		{
			auto [it, fresh] = paths.try_emplace(row.folder);
			if(fresh) it->second = probe(row.folder);
			const auto &disk = it->second;
			auto &group = volumes[disk.key];
			if(group.jobs.empty()) group.disk = disk;
			else group.disk.available = (std::min)(group.disk.available, disk.available);
			group.jobs.push_back(row);
		}
		report result;
		for(auto &[key, group] : volumes)
		{
			if(std::none_of(group.jobs.begin(), group.jobs.end(), [](const job &row) { return row.requested; }))
				continue;
			group.calculate(limit);
			result.push_back(std::move(group));
		}
		std::sort(result.begin(), result.end(), [](const volume &a, const volume &b)
		{
			return a.disk.label < b.disk.label;
		});
		return result;
	}
}
