#!/usr/bin/env python3
"""Fills data/, what Almanac brings along for a desktop without the bar plugins:
the public domain Rider-Waite-Smith cards, their readings, the words for birth
charts and the towns.   tools/bundle.py folder-of-omarchy-tarot folder-of-omarchy-horoscope
Needs Pillow. The cards are made smaller; the towns are packed as Qt's qUncompress reads them."""
import os, shutil, struct, sys, zlib
from PIL import Image

tarot, horoscope = sys.argv[1:]
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'data')
deck, into = tarot + '/decks/rider-waite-smith', out + '/tarot/decks/rider-waite-smith'
os.makedirs(into + '/cards', exist_ok=True)
for name in ['back.jpg'] + ['cards/' + n for n in sorted(os.listdir(deck + '/cards'))]:
    card = Image.open(f'{deck}/{name}').convert('RGB')
    card.resize((600, round(600 * card.height / card.width)), Image.LANCZOS).save(f'{into}/{name}', quality=74, optimize=True, progressive=True)
shutil.copy(deck + '/deck.json', into)
for source, name in ((tarot, 'tarot'), (horoscope, 'horoscope')):
    os.makedirs(f'{out}/{name}/i18n', exist_ok=True)
    shutil.copy(source + '/i18n/en.json', f'{out}/{name}/i18n/en.json')
os.makedirs(out + '/horoscope/data', exist_ok=True)
towns = open(horoscope + '/data/cities.tsv', 'rb').read()
open(out + '/horoscope/data/cities.tsv.z', 'wb').write(struct.pack('>I', len(towns)) + zlib.compress(towns, 9))
