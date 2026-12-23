"""Run offline media integration checks with the packaged yt-dlp and FFmpeg."""

import argparse
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import subprocess
import tempfile
import threading


class Handler(SimpleHTTPRequestHandler):
    def log_message(self, *_):
        pass

    def do_GET(self):
        self.server.requests.append(self.path)
        super().do_GET()


def check(runtime, plugins, root, server):
    origin = f'http://127.0.0.1:{server.server_port}'
    ffmpeg = runtime / 'ffmpeg.exe'
    ffprobe = runtime / 'ffprobe.exe'
    for codec, name in [('aac', 'source.mp4'), ('mp2', 'source.mkv'), ('libopus', 'source.webm')]:
        subprocess.run([ffmpeg, '-nostdin', '-v', 'error', '-f', 'lavfi', '-i', 'color=s=128x72',
                        '-f', 'lavfi', '-i', 'sine=frequency=440', '-t', '1', '-c:a', codec,
                        '-c:v', 'libvpx' if name.endswith('.webm') else 'libx264', root / name], check=True)

    def download(label, args, info):
        output = root / label
        output.mkdir()
        server.requests.clear()
        (output / 'input.json').write_text(json.dumps(info), encoding='utf-8')
        source = ['--no-clean-info-json', '--load-info-json', 'input.json']
        cmd = [runtime / 'yt-dlp.exe', '--ignore-config', '--no-cache-dir', '--no-plugin-dirs',
               '--plugin-dirs', plugins, '--ffmpeg-location', runtime, '--no-progress', '-o', '%(id)s.%(ext)s',
               *args, *source]
        result = subprocess.run(cmd, cwd=output, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                encoding='utf-8', errors='replace', timeout=60)
        if result.returncode:
            raise RuntimeError(f'{label} failed\n{result.stdout}')
        print(label, sorted(p.name for p in output.iterdir()), flush=True)
        return output

    def packets(path):
        return subprocess.check_output([ffmpeg, '-v', 'error', '-i', path, '-map', '0:a:0', '-c:a', 'copy',
                                        '-f', 'hash', '-hash', 'sha256', '-'])

    def streams(path):
        data = subprocess.check_output([ffprobe, '-v', 'error', '-show_entries', 'stream=codec_name',
                                        '-of', 'json', path])
        return [s['codec_name'] for s in json.loads(data)['streams']]

    receipt = ['--print-to-file', 'after_move:[%(filepath)j,%(requested_subtitles.:.filepath|null)j]', 'received.txt']
    audio = ['-f', 'ba/b', '--use-postprocessor', 'QueueOriginalAudio', *receipt]
    for case, name, ext, codec, extra in [
        ('aac-copy', 'source.mp4', 'm4a', 'aac', []),
        ('opus-copy', 'source.webm', 'opus', 'opus', []),
        ('unsupported', 'source.mkv', 'mp3', 'mp3', []),
        ('copy-error', 'source.mp4', 'mp3', 'mp3',
         ['--postprocessor-args', 'QueueOriginalAudio+ffmpeg_o:-f invalid_test_muxer']),
    ]:
        out = download(case, audio + extra, info=dict(id='source', title='source', extractor='generic',
                       extractor_key='Generic', url=origin + '/' + name, ext=name.split('.')[-1]))
        path, tracks = json.loads((out / 'received.txt').read_text(encoding='utf-8'))
        assert not tracks
        media = out / path
        assert media.suffix == '.' + ext and streams(media) == [codec], media
        assert sorted(p.name for p in out.iterdir()) == ['input.json', 'received.txt', media.name]
        assert server.requests.count('/' + name) == 1, server.requests
        if codec != 'mp3':
            assert packets(media) == packets(root / name), case

    # Use the same receipt template and plugin stage as the GUI.
    both = ['--print-to-file', 'after_video:[%(requested_downloads.0.filepath)j,'
            '%(requested_downloads.0.requested_subtitles.:.filepath|null)j,'
            '%(requested_downloads.0.queue_audio_path)j]', 'received.txt']
    for kind, name, ext, codec in [('original', 'source.mp4', 'm4a', 'aac'),
                                   ('original', 'source.mkv', 'mp3', 'mp3'),
                                   ('wav', 'source.mp4', 'wav', 'pcm_s16le'),
                                   ('mp3', 'source.mp4', 'mp3', 'mp3')]:
        args = ['--use-postprocessor', f'QueueCompanionAudio:when=after_move;kind={kind};quality=4', *both]
        out = download('companion-' + kind + '-' + ext, args, dict(id='lesson', title='lesson',
                       extractor='generic', extractor_key='Generic', url=origin + '/' + name, ext=name.split('.')[-1]))
        video, _, audio_path = json.loads((out / 'received.txt').read_text(encoding='utf-8'))
        assert len(streams(out / video)) == 2 and streams(out / audio_path) == [codec]
        assert (out / audio_path).name == 'lesson.audio.' + ext
        if codec == 'aac':
            assert packets(out / audio_path) == packets(out / video)
        assert server.requests.count('/' + name) == 1, server.requests

    def item(key, lang, authored, automatic=()):
        def tracks(codes):
            return {code: [{'ext': 'vtt', 'url': f'{origin}/{code}.vtt'}] for code in codes}
        return dict(id=key, title=key, extractor='generic', extractor_key='Generic',
                    webpage_url=origin + '/source.mp4', url=origin + '/source.mp4', ext='mp4',
                    language=lang, subtitles=tracks(authored), automatic_captions=tracks(automatic))

    for code in ('pl', 'en', 'fr', 'pl-orig', 'de-orig', 'de', 'live_chat'):
        (root / f'{code}.vtt').write_text(f'WEBVTT\n\n00:00:00.000 --> 00:00:00.800\n{code}\n', encoding='utf-8')
    match = ['--write-subs', '--write-auto-subs', '--sub-langs', '(?!)',
             '--use-postprocessor', 'QueueAudioLanguage:when=video']
    sub = [*match, '--skip-download', '--sub-format', 'vtt/best', '--convert-subs', 'srt',
           '--print-to-file', 'after_video:%(requested_downloads.0.requested_subtitles.:.filepath)j', 'received.txt']
    playlist = dict(_type='playlist', id='mixed', title='Mixed', extractor='generic',
                    extractor_key='Generic', entries=[item('one', 'pl-PL', ['en', 'pl'], ['pl-orig']),
                    item('two', 'fr', ['en'], ['fr']), item('three', None, ['en'], ['de', 'de-orig'])])
    out = download('mixed languages', sub, info=playlist)
    assert sorted(server.requests) == ['/de-orig.vtt', '/fr.vtt', '/pl.vtt'], server.requests
    receipts = [json.loads(line) for line in (out / 'received.txt').read_text(encoding='utf-8').splitlines()]
    assert len(receipts) == 3 and all(len(r) == 1 and (out / r[0]).is_file() for r in receipts), receipts
    assert {p.name for p in out.glob('*.srt')} == {'one.pl.srt', 'two.fr.srt', 'three.de-orig.srt'}
    for key, lang in [('missing', 'pl'), ('unknown', None)]:
        out = download(key, match, info=item(key, lang, ['en', 'live_chat']))
        assert server.requests == ['/source.mp4'] and (out / f'{key}.mp4').is_file(), server.requests
    out = download('missing-sub-only', sub, info=item('missing', 'pl', ['en']))
    assert not server.requests and not list(out.glob('*.srt'))
    out = download('manual', ['--write-subs', '--sub-langs', 'en', '--skip-download'],
                   info=item('manual', 'pl', ['en', 'pl']))
    assert server.requests == ['/en.vtt'] and (out / 'manual.en.vtt').is_file()
    # A translated track with the desired label is still a translation.
    translated = item('translated', 'pl', [], ['pl'])
    translated['automatic_captions']['pl'][0]['url'] += '?tlang=pl'
    download('translated', sub, translated)
    assert not server.requests, server.requests
    split = item('split', 'en', ['en', 'pl'])
    split.pop('url')
    split['formats'] = [
        dict(format_id='a', vcodec='none', acodec='aac', ext='m4a', language='pl', url=origin + '/source.mp4'),
        dict(format_id='v', vcodec='avc1', acodec='none', ext='mp4', url=origin + '/source.mp4'),
    ]
    download('selected audio', [*sub, '-f', 'v+a'], split)
    assert server.requests == ['/pl.vtt'], server.requests
    out = download('audio and captions', [*audio, *match], item('both', 'pl', ['en', 'pl']))
    assert sorted(server.requests) == ['/pl.vtt', '/source.mp4'], server.requests
    assert (out / 'both.pl.vtt').is_file() and streams(out / 'both.m4a') == ['aac']
    media, tracks = json.loads((out / 'received.txt').read_text(encoding='utf-8'))
    assert out / media == out / 'both.m4a' and [out / path for path in tracks] == [out / 'both.pl.vtt']
    multi = ['--write-subs', '--sub-langs', 'en,pl', '--convert-subs', 'srt', *receipt]
    out = download('video and two captions', multi, item('many', 'pl', ['en', 'pl']))
    media, tracks = json.loads((out / 'received.txt').read_text(encoding='utf-8'))
    assert out / media == out / 'many.mp4'
    assert {out / path for path in tracks} == {out / 'many.en.srt', out / 'many.pl.srt'}
    assert all((out / path).is_file() for path in [media, *tracks])
    print('All checks passed.')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('runtime', type=Path)
    parser.add_argument('--plugins', type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix='queue media ') as temp:
        server = ThreadingHTTPServer(('127.0.0.1', 0), partial(Handler, directory=temp))
        server.requests = []
        thread = threading.Thread(target=server.serve_forever)
        thread.start()
        try:
            check(args.runtime.resolve(), (args.plugins or args.runtime / 'queue-tools').resolve(), Path(temp), server)
        finally:
            server.shutdown()
            thread.join()
            server.server_close()


if __name__ == '__main__':
    main()
