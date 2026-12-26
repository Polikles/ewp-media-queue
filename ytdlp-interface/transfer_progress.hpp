#pragma once

#include "media_estimate.hpp"
#include <charconv>
#include <string_view>

namespace transfer_progress
{
	// Use the actual selection made for this download, not a percent reset
	// (retries also reset the counter) or a guess from earlier inspection.
	inline constexpr auto arguments =
		L"--print \"before_dl:[ewp-plan]%(requested_formats.:.{format_id,filesize,filesize_approx})j\" "
		L"--no-quiet --progress --progress-template \"download:[ewp-transfer]%(info.format_id)j\t"
		L"%(progress.total_bytes)j\t%(progress.total_bytes_estimate)j\t%(progress.downloaded_bytes)j\t"
		L"%(progress.status)s\t%(progress._default_template)s\" ";

	class tracker
	{
		using json = nlohmann::json;
		using bytes = disk_space::bytes;
		struct stream
		{
			std::string id;
			bytes length;
		};
		std::vector<stream> streams;
		std::string stage;
		bool single {};

		static bytes number(std::string_view text)
		{
			bytes n {};
			auto end = text.data() + text.size();
			auto result = std::from_chars(text.data(), end, n);
			return result.ec == std::errc{} && result.ptr == end ? n : 0;
		}

		void plan(std::string_view data)
		{
			stage.clear();
			streams.clear();
			const auto list = json::parse(data, nullptr, false);
			single = data == "NA\n" || data == "NA" || (list.is_array() && list.empty());
			if(!list.is_array()) return;
			for(const auto &item : list)
			{
				auto id = item.find("format_id");
				if(id == item.end() || !id->is_string()) { streams.clear(); return; }
				streams.push_back({id->get<std::string>(), disk_space::media_bytes(item).value_or(0)});
			}
		}

	public:
		const std::string &prefix() const { return stage; }
		bytes total() const
		{
			bytes sum {};
			for(const auto &part : streams)
				if(!part.length || !disk_space::add(sum, part.length)) return 0;
			return sum;
		}

		// Consume private markers. Keep the normal yt-dlp progress text for
		// the log, ETA parser and detailed progress bar.
		bool update(std::string &line)
		{
			constexpr std::string_view start {"[ewp-plan]"}, progress {"[ewp-transfer]"};
			std::string_view data {line};
			if(data.starts_with(start))
			{
				plan(data.substr(start.size()));
				line.clear();
				return true;
			}
			if(!data.starts_with(progress)) return false;
			data.remove_prefix(progress.size());
			std::string_view fields[5];
			for(auto &field : fields)
			{
				auto end = data.find('\t');
				if(end == data.npos) { line.clear(); return false; }
				field = data.substr(0, end);
				data.remove_prefix(end + 1);
			}
			const auto id = json::parse(fields[0], nullptr, false);
			stage.clear();
			if(id.is_string())
			{
				if(single && streams.empty()) streams.push_back({id.get<std::string>(), 0});
				for(size_t i = 0; i < streams.size(); ++i)
				{
					auto &part = streams[i];
					if(part.id != id.get_ref<const std::string &>()) continue;
					if(streams.size() > 1)
						stage = std::to_string(i + 1) + "/" + std::to_string(streams.size()) + "  ";
					const auto length = number(fields[1]), downloaded = number(fields[3]);
					const auto estimate = number(fields[2]);
					if(fields[4] == "finished" && downloaded) part.length = downloaded;
					else if(length) part.length = length;
					else if(downloaded >= 262144 && estimate >= downloaded) part.length = estimate;
					break;
				}
			}
			line = "[download] " + std::string(data);
			return true;
		}
	};
}
