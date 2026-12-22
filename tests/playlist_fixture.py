"""Synthetic yt-dlp extractor for the Windows playlist dialog. Test installations only."""
from pathlib import Path
import time

from yt_dlp.extractor.common import InfoExtractor
from yt_dlp.utils import ExtractorError


class QueueTestIE(InfoExtractor):
    _VALID_URL = r'https://(?:www\.youtube\.com/(?:watch\?v=|playlist\?list=)|youtu\.be/)(?P<id>Qlesson\d{4}|PLQueueTest\w*)(?:[?&#]|$)'

    def _real_extract(self, url):
        video = self._match_id(url)
        if 'list=PLQueueTest' in url:
            if 'TestError' in url:
                raise ExtractorError('Synthetic playlist failure', expected=True)
            if 'TestSlow' in url:
                time.sleep(8)
            offset = 5 if 'TestTwo' in url else 0
            entries = []
            for n in (1, 2, 3, 4, 2, 5):
                vid = f'Qlesson{n + offset:04d}'
                private = n == 3
                entries.append(self.url_result(
                    f'https://www.youtube.com/watch?v={vid}', ie='Youtube', video_id=vid,
                    video_title='[Private video]' if private else f'Lesson {n + offset}',
                    availability='private' if private else 'unlisted'))
            return self.playlist_result(entries, 'PLQueueTest', 'Sample course')
        lesson = int(video[-4:])
        port_file = Path('fixture-port.txt')
        port = int(port_file.read_text(encoding='ascii')) if port_file.exists() else 8765
        if lesson == 10:
            time.sleep(4)
        return {
            'id': video, 'title': f'Lesson {lesson}',
            'url': f'http://127.0.0.1:{port}/lesson-{(lesson-1)%3+1}.mp4',
            'ext': 'mp4', 'duration': (lesson-1)%3+2,
            'width': 320, 'height': 240, 'format_id': '18',
            'language': 'pl', 'subtitles': {'pl': [{'ext': 'vtt', 'url': f'http://127.0.0.1:{port}/pl.vtt'}]},
            'filesize': 54321, 'vcodec': 'h264', 'acodec': 'aac',
        }
