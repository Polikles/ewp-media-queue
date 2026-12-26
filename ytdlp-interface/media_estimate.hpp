#pragma once

#include "disk_space.hpp"
#include "json.hpp"
#include <sstream>

enum class output_mode { video, original_audio, wav, mp3, subtitles, video_original, video_wav, video_mp3 };

NLOHMANN_JSON_SERIALIZE_ENUM(output_mode, {
	{output_mode::video, "video"}, {output_mode::original_audio, "original_audio"},
	{output_mode::wav, "wav"}, {output_mode::mp3, "mp3"}, {output_mode::subtitles, "subtitles"},
	{output_mode::video_original, "video_original"}, {output_mode::video_wav, "video_wav"},
	{output_mode::video_mp3, "video_mp3"}
})


inline bool has_companion(output_mode mode)
{
	return mode == output_mode::video_original || mode == output_mode::video_wav || mode == output_mode::video_mp3;
}

inline bool includes_video(output_mode mode) { return mode == output_mode::video || has_companion(mode); }

// Zero keeps the existing preference-based choice in saved jobs.
inline constexpr unsigned best_available = (std::numeric_limits<unsigned>::max)();
inline std::string height_name(unsigned value)
{
	if(!value) return "Preferences";
	return value == best_available ? "Best available" : std::to_string(value) + "p";
}

inline const wchar_t *mp3_quality(unsigned preset) { return preset == 1 ? L"4" : preset == 2 ? L"7" : L"0"; }
inline const wchar_t *companion_kind(output_mode mode)
{
	return mode == output_mode::video_wav ? L"wav" : mode == output_mode::video_mp3 ? L"mp3" : L"original";
}


namespace disk_space
{
	using nlohmann::json;

	inline amount positive_bytes(double value)
	{
		if(value >= 1 && value < static_cast<double>((std::numeric_limits<bytes>::max)()))
			return static_cast<bytes>(value);
		return {};
	}

	inline double positive_number(const json &record, const char *key)
	{
		auto field = record.find(key);
		return field != record.end() && field->is_number() && *field > 0 ? field->get<double>() : 0.;
	}

	inline amount media_bytes(const json &media, double duration = 0)
	{
		for(const auto *key : {"filesize", "filesize_approx"})
		{
			const auto it = media.find(key);
			if(it == media.end() || !it->is_number()) continue;
			if(it->is_number_unsigned() && it->get<bytes>()) return it->get<bytes>();
			if(auto value = positive_bytes(it->get<double>())) return value;
		}
		// yt-dlp reports rates in decimal kilobits per second. Never use
		// just the audio rate as a size for an entire movie.
		if(const double own = positive_number(media, "duration")) duration = own;
		double rate = positive_number(media, "tbr");
		if(!rate)
		{
			const bool audio = !media.contains("acodec") || media["acodec"] != "none";
			const bool video = !media.contains("vcodec") || media["vcodec"] != "none";
			const auto abr = positive_number(media, "abr"), vbr = positive_number(media, "vbr");
			if((audio && !abr) || (video && !vbr)) return {};
			rate = (audio ? abr : 0) + (video ? vbr : 0);
		}
		return positive_bytes(rate * duration * 125.);
	}

	struct options
	{
		output_mode mode {output_mode::video};
		unsigned height {};
		std::string selector;
		bool rewrite {}, extras {};
	};

	inline bool stream(const json &format, const char *codec)
	{
		auto it = format.find(codec);
		return it != format.end() && it->is_string() && *it != "none";
	}

	inline estimate media(const json &info, const options &opt)
	{
		if(opt.mode == output_mode::subtitles)
			return {std::nullopt, 0};

		if(has_companion(opt.mode))
		{
			auto movie = opt;
			movie.mode = output_mode::video;
			auto size = media(info, movie);
			const auto audio = opt.mode == output_mode::video_wav ? output_mode::wav :
				opt.mode == output_mode::video_mp3 ? output_mode::mp3 : output_mode::original_audio;
			auto track = media(info, {audio, 0, {}, false, false});
			if(!size.output || !track.output || !add(*size.output, *track.output)) size.output.reset();
			return size;
		}

		const auto formats = info.find("formats");
		const bool have_formats = formats != info.end() && formats->is_array() && !formats->empty();
		const double duration = positive_number(info, "duration");
		auto stream_size = [&](const json &format) -> amount
		{
			// A requested stream can be just a summary of a full format record.
			if(have_formats && format.contains("format_id") && !positive_number(format, "filesize"))
			{
				for(const auto &candidate : *formats)
					if(candidate.contains("format_id") && candidate["format_id"] == format["format_id"])
					{
						if(positive_number(candidate, "filesize") || !positive_number(format, "filesize_approx"))
							if(auto size = media_bytes(candidate, duration)) return size;
						break;
					}
			}
			return media_bytes(format, duration);
		};
		const bool audio_only = opt.mode != output_mode::video;
		auto video = [&](amount size, bool merge) -> estimate
		{
			// A direct .part becomes the final file. Merges and rewrites can
			// temporarily retain the original streams alongside their result.
			return {size, merge || opt.rewrite ? size : amount{0}, opt.extras};
		};

		if(audio_only || opt.height)
		{
			// Mirror ba/b and the capped video selector, in reverse preference order.
			const json *audio {}, *picture {}, *combined {};
			auto consider = [&](const json &format)
			{
				const bool a = stream(format, "acodec"), v = stream(format, "vcodec");
				if(a && !v && !audio) audio = &format;
				const auto height = format.find("height");
				if(v && (audio_only || opt.height == best_available || (height != format.end() && height->is_number() && *height <= opt.height)))
				{
					if(!picture) picture = &format;
					if(a && !combined) combined = &format;
				}
			};
			if(have_formats)
				for(auto it = formats->rbegin(); it != formats->rend(); ++it) consider(*it);
			else consider(info);

			if(audio_only)
			{
				const auto *source = audio ? audio : combined;
				auto input = source ? media_bytes(*source, duration) : (have_formats ? amount{} : media_bytes(info));
				amount output;
				if(opt.mode == output_mode::original_audio && audio)
					output = input;
				if(opt.mode == output_mode::wav && info.contains("duration") && info["duration"].is_number())
				{
					auto field = [&](const char *key, double fallback)
					{
						return source && source->contains(key) && (*source)[key].is_number() && (*source)[key] > 0
							? (*source)[key].get<double>() : fallback;
					};
					output = positive_bytes(info["duration"].get<double>() * field("asr", 48000) * field("audio_channels", 2) * 2);
					if(output && !add(*output, 44)) output.reset();
				}
				// The input survives extraction until FFmpeg has finished writing.
				// MP3 VBR and audio extracted from combined streams have unknown output sizes.
				if(opt.rewrite && input && output) input = (std::max)(*input, *output);
				return {output, input, opt.extras};
			}
			if(!picture || !audio || picture == combined)
				return video(combined ? media_bytes(*combined, duration) : amount{}, false);
			auto v = media_bytes(*picture, duration), a = media_bytes(*audio, duration);
			return video(v && a && add(*v, *a) ? v : amount{}, true);
		}

		bytes total {};
		size_t streams {};
		auto include = [&](const json &format)
		{
			++streams;
			const auto size = stream_size(format);
			return size && add(total, *size);
		};
		if(opt.selector.empty())
		{
			const auto requested = info.find("requested_formats");
			if(requested == info.end() || !requested->is_array() || requested->empty())
			{
				if(auto size = stream_size(info)) return video(size, false);
				if(!have_formats) return video({}, false);
				if(info.contains("format_id") && info["format_id"].is_string())
				{
					auto selected = opt;
					selected.selector = info["format_id"].get<std::string>();
					if(!selected.selector.empty()) return media(info, selected);
				}
				// No explicit selection. Use the same ranked streams as bv*+ba/b.
				auto ranked = opt;
				ranked.height = best_available;
				return media(info, ranked);
			}
			for(const auto &format : *requested)
				if(!include(format))
				{
					// A merged record can report only the known component's
					// bitrate. Do not silently turn a partial sum into a total.
					if(requested->size() == 1) return video(media_bytes(info), false);
					return video(positive_bytes(positive_number(info, "filesize")), true);
				}
		}
		else
		{
			if(!have_formats) return {};
			std::istringstream format_ids {opt.selector};
			std::string id;
			while(std::getline(format_ids, id, '+'))
			{
				if(id == "mergeall")
				{
					const auto before = streams;
					for(const auto &format : *formats)
						if(format.contains("vcodec") && format["vcodec"] == "none" &&
							stream(format, "acodec") && !include(format)) return {};
					if(before == streams) return {};
					continue;
				}
				const auto format = std::find_if(formats->begin(), formats->end(), [&](const auto &candidate)
				{
					return candidate.contains("format_id") && candidate["format_id"] == id;
				});
				if(format == formats->end() || !include(*format)) return {};
			}
		}
		return video(total ? amount{total} : amount{}, streams > 1);
	}
}
