#!/usr/bin/env -S uv run --script
# /// script
# dependencies = ["pyshp", "shapely", "pillow", "numpy"]
# ///
"""Makes src/rainmap/map from Natural Earth (public domain, https://www.naturalearthdata.com).

    tools/map-data.py FOLDER     the folder its files are unpacked in

world.map: qCompress'd. All numbers are little-endian. A count of names, each a length
byte and UTF-8; then shapes until the end: layer, kind, first zoom times ten (a byte
each), name (u16), number of points (u32), then points as zigzag varints, each the step
from the last, on a Web Mercator square 2^20 wide. A shape that is an area lists its
rings one after the other, each with its own count, 0 after the last.

land-X-Y.jpg: land cover and relief, 8 by 4 squares of 45 degrees.
"""
import struct, sys, zlib
from pathlib import Path
import numpy as np, shapefile, shapely
from PIL import Image, ImageFilter
from shapely.geometry import LineString, MultiPolygon, Polygon, box, shape
Image.MAX_IMAGE_PIXELS = None

LAND, LAKE, RIVER, STATE, BORDER, ROAD, TOWN = range(7)
SIDE, FINE = 1 << 20, 5             # FINE: how far a line may stray, a third of a pixel at zoom 8
here = Path(sys.argv[1]); out = Path(__file__).resolve().parent.parent / 'src/rainmap/map'; out.mkdir(parents=True, exist_ok=True)
names, index, body, sizes = [''], {'': 0}, bytearray(), {}

def flat(pts):
    p = np.asarray(pts, float)[:, :2]
    lat = np.radians(np.clip(p[:, 1], -85, 85))
    return np.column_stack(((p[:, 0] + 180) / 360 * SIDE, (1 - np.arcsinh(np.tan(lat)) / np.pi) / 2 * SIDE))

def name_of(text):
    text = (text or '').strip().replace('\0', '')
    if text not in index:
        index[text] = len(names); names.append(text)
    return index[text]

def varints(numbers):
    b = bytearray()
    for n in numbers:
        n = (n << 1) ^ (n >> 63)
        while n > 127:
            b.append(n & 127 | 128); n >>= 7
        b.append(n)
    return b

def points(p):
    q = np.rint(np.asarray(p)).astype(int)
    keep = np.r_[True, np.any(np.diff(q, axis=0) != 0, axis=1)]; q = q[keep]
    return struct.pack('<I', len(q)) + varints(np.diff(q, axis=0, prepend=[[0, 0]]).ravel().tolist())

def put(layer, kind, zoom, name, rings):
    data = struct.pack('<BBBH', layer, kind, min(255, max(0, round(float(zoom or 0) * 10))), name_of(name)) + b''.join(map(points, rings))
    if layer in (LAND, LAKE): data += struct.pack('<I', 0)
    body.extend(data); sizes[layer] = sizes.get(layer, 0) + len(data)

def read(name):
    r = shapefile.Reader(str(next(here.glob(f'**/{name}.shp'))), encoding='utf-8', encodingErrors='replace')
    keys = [f[0].lower() for f in r.fields[1:]]
    for s in r.iterShapeRecords():
        if s.shape.shapeType: yield s.shape, dict(zip(keys, s.record))

def areas(g):
    return [a for a in getattr(g, 'geoms', [g]) if isinstance(a, Polygon) and a.area > 60]

def area(layer, zoom, name, s, cells):
    for a in [shape(s.__geo_interface__)]:
        for one in getattr(a, 'geoms', [a]):
            g = shapely.make_valid(Polygon(flat(one.exterior.coords), [flat(r.coords) for r in one.interiors])).simplify(FINE)
            step = SIDE // 32
            x0, y0, x1, y1 = [int(v // step) for v in g.bounds]
            parts = [g] if not cells or (x0, y0) == (x1, y1) else [shapely.intersection(g, box(x * step, y * step, (x + 1) * step, (y + 1) * step)) for x in range(x0, x1 + 1) for y in range(y0, y1 + 1)]
            for part in parts:
                for q in areas(part) if not isinstance(part, MultiPolygon) else [q for m in part.geoms for q in areas(m)]:
                    put(layer, 0, zoom, name, [q.exterior.coords, *(r.coords for r in q.interiors)])

def lines(layer, kind, zoom, name, s):
    ends = [*s.parts, len(s.points)]
    for a, b in zip(ends, ends[1:]):
        if b - a > 1:
            line = LineString(flat(s.points[a:b])).simplify(FINE)
            if line.length > 8: put(layer, kind, zoom, name, [line.coords])

for s, r in read('ne_10m_land'): area(LAND, 0, '', s, True)
for s, r in read('ne_10m_minor_islands'): area(LAND, r['min_zoom'], '', s, True)
for s, r in read('ne_10m_lakes'): area(LAKE, r['min_zoom'], r['name'] if r['scalerank'] < 3 else '', s, False)
for f in 'ne_10m_rivers_lake_centerlines', 'ne_10m_rivers_north_america', 'ne_10m_rivers_europe':
    for s, r in read(f):
        if 'Lake' not in r['featurecla'] and r['scalerank'] <= 11: lines(RIVER, int(r['scalerank']), r['min_zoom'], '', s)
for s, r in read('ne_10m_admin_1_states_provinces_lines'):
    if r['featurecla'] == 'Admin-1 boundary' and r['min_zoom'] <= 8: lines(STATE, 0, r['min_zoom'], '', s)
for s, r in read('ne_10m_admin_0_boundary_lines_land'):
    lines(BORDER, 0 if r['featurecla'].startswith('International') else 1, r['min_zoom'], '', s)
for s, r in read('ne_10m_roads'):
    if r['featurecla'] == 'Road' and r['scalerank'] <= 8:
        big = r['type'] == 'Major Highway' or r['expressway']
        lines(ROAD, (1 if big else 0) + (2 if r['type'] == 'Beltway' else 0), r['min_zoom'], f"{r['prefix'] or ''}{r['name'] or ''}" if big else '', s)
for s, r in sorted(read('ne_10m_populated_places'), key=lambda t: (t[1]['scalerank'], -t[1]['pop_max'])):
    if r['featurecla'] != 'Historic place':
        put(TOWN, 2 if r['featurecla'].startswith('Admin-0 cap') else 1 if r['pop_max'] >= 500000 else 0, r['min_zoom'], r['name'], [flat([s.points[0]])])

head = struct.pack('<H', len(names)) + b''.join(bytes([len(n.encode())]) + n.encode() for n in names)
raw = head + bytes(body)
(out / 'world.map').write_bytes(struct.pack('>I', len(raw)) + zlib.compress(raw, 9))
print('world.map', (out / 'world.map').stat().st_size, 'bytes from', len(raw), {n: sizes.get(i) for i, n in enumerate('land lake river state border road town'.split())})

picture = next(here.glob('**/NE1_HR_LC_SR_W.tif'), None)
if picture:
    wide = Image.open(picture).convert('RGB').resize((10800, 5400), Image.LANCZOS)
    # The land's colors reach out over the water, so that no blue lies along the shore,
    # and the open sea is one color, which takes no room.
    p = np.asarray(wide).astype(np.float32); water = p[..., 2] > p[..., 0] + 12
    solid = Image.fromarray(np.where(water, 0, 255).astype(np.uint8)); near = 6
    weight = np.asarray(solid.filter(ImageFilter.BoxBlur(near))).astype(np.float32) / 255
    spread = [np.asarray(Image.fromarray(np.where(water, 0, p[..., c]).astype(np.uint8)).filter(ImageFilter.BoxBlur(near))).astype(np.float32) for c in range(3)]
    for c in range(3):
        p[..., c] = np.where(water, np.where(weight > 0.02, np.minimum(255, spread[c] / np.maximum(weight, 0.02)), 128), p[..., c])
    wide = Image.fromarray(p.astype(np.uint8))
    for x in range(8):
        for y in range(4):
            wide.crop((x * 1350, y * 1350, (x + 1) * 1350, (y + 1) * 1350)).save(out / f'land-{x}-{y}.jpg', quality=62, optimize=True, progressive=False)
    print('land', sum(f.stat().st_size for f in out.glob('land-*.jpg')), 'bytes')
