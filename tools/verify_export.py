"""Run from the repo root after tools/export_test.cpp."""
import json
from xml.etree import ElementTree as ET
from pathlib import Path
import gzip

root = ET.parse('.pio/test.gpx').getroot()
assert root.tag == '{http://www.topografix.com/GPX/1/1}gpx'
assert root.get('version') == '1.1'
assert root.findtext('.//{*}name') == 'HikingGPS_2024-02-29_123456Z'
segments = root.findall('.//{*}trkseg')
assert [len(s) for s in segments] == [37, 4059]
first, second = segments[0][:2]
assert first.get('lat') == '-12.3456789' and len(first) == 0
assert second.findtext('{*}ele') == '-39'
assert second.findtext('{*}time') == '2024-02-29T12:34:56Z'
track = json.loads(Path('.pio/test.json').read_bytes())
assert len(track['points']) == 4096 and track['points'][37][3] == 1
gz = Path('src/web_gz.h').read_text().split('{')[1].split('}')[0]
assert gzip.decompress(bytes(map(int, gz.split(',')))) == Path('web/index.html').read_bytes()
print('GPX 1.1, time, elevation, segments, JSON and gzip OK')
