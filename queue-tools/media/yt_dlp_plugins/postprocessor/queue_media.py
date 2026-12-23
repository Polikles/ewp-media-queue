"""Per-entry media policies, loaded only by GUI commands that request them."""

import os
import tempfile
from pathlib import Path
from urllib.parse import parse_qs, urlsplit

from yt_dlp.postprocessor.common import PostProcessor
from yt_dlp.postprocessor.ffmpeg import FFmpegExtractAudioPP, FFmpegPostProcessor
from yt_dlp.utils import PostProcessingError


class _CopyFailed(Exception):
    pass


class QueueOriginalAudioPP(FFmpegExtractAudioPP):
    """Keep yt-dlp's native audio mapping and recover from an actual stream-copy failure."""

    def __init__(self, downloader=None):
        super().__init__(downloader, preferredcodec='best', preferredquality='0',
                         nopostoverwrites=downloader.params.get('overwrites') is False)

    def run_ffmpeg(self, path, out_path, codec, more_opts):
        if codec != 'copy':
            self.to_screen('No direct audio mapping. Encoding MP3 from the downloaded file.')
            return super().run_ffmpeg(path, out_path, codec, more_opts)

        # A failed mux must not leave a partial output next to a successful MP3.
        target = Path(out_path)
        with tempfile.TemporaryDirectory(dir=target.parent) as folder:
            staged = Path(folder) / ('audio' + target.suffix)
            try:
                super().run_ffmpeg(path, str(staged), codec, more_opts)
            except PostProcessingError as error:
                raise _CopyFailed(str(error)) from error
            os.replace(staged, target)

    def run(self, info):
        try:
            return super().run(info)
        except _CopyFailed as error:
            self.report_warning(f'Cannot copy audio ({error}). Encoding MP3 from the downloaded file.')
            fallback = FFmpegExtractAudioPP(
                self._downloader, preferredcodec='mp3', preferredquality='0',
                nopostoverwrites=self._downloader.params.get('overwrites') is False)
            return fallback.run(info)


class QueueCompanionAudioPP(FFmpegPostProcessor):
    """Produce a sidecar from the final local movie, keeping its own soundtrack."""

    def __init__(self, downloader=None, kind='original', quality='0'):
        super().__init__(downloader)
        if kind not in ('original', 'wav', 'mp3') or quality not in ('0', '4', '7'):
            raise PostProcessingError('Invalid companion audio preset')
        self.kind, self.quality = kind, quality

    def run(self, info):
        movie = Path(info['filepath'])
        codec = self.get_audio_codec(str(movie))
        if not codec:
            raise PostProcessingError('Cannot extract a separate file without an audio stream')
        direct = {'aac': 'm4a', 'opus': 'opus', 'vorbis': 'ogg', 'mp3': 'mp3',
                  'flac': 'flac', 'alac': 'm4a', 'ac3': 'ac3', 'eac3': 'eac3'}
        with tempfile.TemporaryDirectory(dir=movie.parent) as folder:
            def extract(ext, options):
                temp = Path(folder) / ('track.' + ext)
                self.run_ffmpeg(str(movie), str(temp),
                                ['-map', '0:a:0', '-vn', '-sn', '-dn', *options])
                if not temp.is_file() or not temp.stat().st_size:
                    raise PostProcessingError('Empty companion audio')
                return temp

            audio = None
            if self.kind == 'original' and codec in direct:
                try:
                    audio = extract(direct[codec], ['-c:a', 'copy'])
                except PostProcessingError as error:
                    self.report_warning(f'Cannot copy audio ({error}). Encoding MP3 instead.')
            if audio is None:
                if self.kind == 'wav':
                    audio = extract('wav', ['-c:a', 'pcm_s16le'])
                else:
                    # Use a fresh name after a failed attempt to copy an MP3.
                    (Path(folder) / 'track.mp3').unlink(missing_ok=True)
                    audio = extract('mp3', ['-c:a', 'libmp3lame', '-q:a', self.quality])

            # Publish atomically without replacing a pre-existing user file.
            for index in range(1, 1001):
                suffix = '' if index == 1 else f' ({index})'
                dest = movie.with_name(f'{movie.stem}.audio{suffix}{audio.suffix}')
                try:
                    if os.name == 'nt':
                        os.rename(audio, dest)
                    else:
                        os.link(audio, dest)
                    break
                except FileExistsError:
                    continue
                except OSError as error:
                    raise PostProcessingError(f'Could not save companion audio: {error}') from error
            else:
                raise PostProcessingError('No free companion filename')
        info['queue_audio_path'] = str(dest)
        self.to_screen(f'Saved separate audio: {dest}')
        return [], info


def _language(tag):
    if not isinstance(tag, str):
        return ''
    tag = tag.strip().lower().replace('_', '-').removesuffix('-orig')
    return '' if tag.split('-')[0] in ('und', 'mul', 'zxx', 'unknown') else tag


def audio_language(info):
    for track in info.get('requested_formats') or ():
        if track.get('acodec') not in ('none', None) and _language(track.get('language')):
            return _language(track['language'])
    if _language(info.get('language')):
        return _language(info['language'])

    original = {_language(f.get('language')) for f in info.get('formats') or ()
                if f.get('acodec') not in ('none', None)
                and 'original' in (f.get('format_note') or '').lower()}
    original.discard('')
    if len(original) == 1:
        return original.pop()
    markers = {_language(k) for k in info.get('automatic_captions') or {} if k.endswith('-orig')}
    return markers.pop() if len(markers) == 1 else ''


def _matches(tag, audio):
    if not audio or not tag or tag.split('-')[0] != audio.split('-')[0]:
        return False
    # A regional variant may match the base language, but never mix explicit scripts.
    def script(code):
        return next((part for part in code.split('-')[1:] if len(part) == 4 and part.isalpha()), None)
    return not (script(tag) and script(audio) and script(tag) != script(audio))


def select_track(info, audio, preference):
    candidates = []
    for source in ('subtitles', 'automatic_captions'):
        for code, tracks in (info.get(source) or {}).items():
            tag = _language(code)
            if code == 'live_chat' or not _matches(tag, audio):
                continue
            usable = [t for t in tracks or () if isinstance(t, dict) and (t.get('url') or t.get('data'))
                      and 'tlang' not in parse_qs(urlsplit(t.get('url') or '').query)]
            if not usable:
                continue
            score = (source != 'subtitles', tag != audio, not code.endswith('-orig'),
                     tag != audio.split('-')[0], code)
            candidates.append((score, code, usable))
    if not candidates:
        return {}
    _, code, tracks = min(candidates, key=lambda row: row[0])
    for ext in preference.split('/'):
        for track in reversed(tracks):
            if ext == 'best' or track.get('ext') == ext:
                return {code: dict(track)}
    return {code: dict(tracks[-1])}


class QueueAudioLanguagePP(PostProcessor):
    """Select after yt-dlp resolves each entry's audio, before it downloads captions."""

    def run(self, info):
        audio = audio_language(info)
        tracks = select_track(info, audio, self._downloader.params.get('subtitlesformat') or 'best')
        info['requested_subtitles'] = tracks
        if tracks:
            self.to_screen(f'Audio {audio}, subtitle track {next(iter(tracks))}')
        else:
            reason = (f'No matching subtitles for audio language {audio}.' if audio
                      else 'Audio language is unknown.')
            self.report_warning(reason + ' Select a subtitle track manually to override.')
        return [], info
