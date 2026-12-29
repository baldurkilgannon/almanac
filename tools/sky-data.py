#!/usr/bin/env python3
"""Writes src/sky/SkyData.js from d3-celestial's data files (BSD licence):
tools/sky-data.py <folder with stars.6.json, starnames.json, constellations.json
and constellations.lines.json>. Checks each Wikipedia title it writes, online."""
import json, pathlib, subprocess, sys, time, urllib.parse
src = pathlib.Path(sys.argv[1]); load = lambda f: json.loads((src / f).read_text())
FAINTEST, NAMED = 5.0, 2.6
ALSO = {"Polaris", "Albireo", "Mizar", "Alcor", "Megrez", "Mira", "Algol", "Alcyone", "Sulafat", "Sheliak"}
stars, names, named = load("stars.6.json")["features"], load("starnames.json"), []
flat, count = [], 0
for s in sorted(stars, key=lambda s: s["properties"]["mag"]):
    m, (ra, dec) = s["properties"]["mag"], s["geometry"]["coordinates"]
    if m > FAINTEST: continue
    flat += [round(ra % 360, 2), round(dec, 2), round(m, 1), round(float(s["properties"]["bv"] or 0.5), 1)]
    n = names.get(str(s["id"]), {})
    if n.get("name") and n["name"] not in ("Mula", "Saik") and (m <= NAMED or n["name"] in ALSO): named.append([count, n["name"], n["c"]])
    count += 1
EN = {"Ursa Major": "Great Bear", "Ursa Minor": "Little Bear", "Puppis": "Stern", "Pictor": "Easel", "Pyxis": "Mariner's Compass", "Circinus": "Drawing Compass", "Norma": "Set Square", "Libra": "Scales", "Capricornus": "Sea Goat", "Aquarius": "Water Bearer", "Leo Minor": "Little Lion", "Virgo": "Maiden", "Hydrus": "Water Snake", "Ophiuchus": "Serpent Bearer", "Orion": "Hunter", "Eridanus": "River", "Mensa": "Table Mountain", "Serpens Caput": "Serpent", "Cetus": "Sea Monster", "Crux": "Southern Cross"}
places = {}
for c in load("constellations.json")["features"]:
    p = c["properties"]; key = p["desig"]
    places.setdefault(key, dict(id=key, name=p["name"], en=EN.get(p["name"], p["en"].replace("\u2005", " ")), rank=int(p["rank"]), at=[round(c["geometry"]["coordinates"][0] % 360, 1), round(c["geometry"]["coordinates"][1], 1)], lines=[]))
for c in load("constellations.lines.json")["features"]:
    key = c["id"][:3]
    if key in places: places[key]["lines"] += [[round(v, 2) for p in line for v in (p[0] % 360, p[1])] for line in c["geometry"]["coordinates"]]
ARTICLE = {"Navi": "Gamma Cassiopeiae"}
def standing(titles):
    good = {}
    for i in range(0, len(titles), 50):
        q = urllib.parse.urlencode(dict(action="query", format="json", redirects=1, prop="pageprops", ppprop="disambiguation", titles="|".join(titles[i:i + 50])))
        d = json.loads(subprocess.run(["curl", "-s", "--max-time", "20", "-A", "link-check/1.0", "https://en.wikipedia.org/w/api.php?" + q], capture_output=True, text=True).stdout)["query"]
        to = {r["from"]: r["to"] for r in d.get("redirects", [])}; pages = {p["title"]: p for p in d["pages"].values()}
        for t in titles[i:i + 50]:
            p = pages.get(to.get(t, t)); good[t] = bool(p) and "missing" not in p and "pageprops" not in p
        time.sleep(0.3)
    return good
want = [f"{c['name']} (constellation)" for c in places.values()] + [c["name"] for c in places.values()] + [f"{n[1]} (star)" for n in named] + [n[1] for n in named]
ok = standing(sorted(set(want)))
for c in places.values(): c["wiki"] = next((t for t in (f"{c['name']} (constellation)", c["name"]) if ok[t]), "Constellation"); 
for n in named: n.append(next((t for t in (f"{n[1]} (star)", n[1]) if ok[t]), ARTICLE.get(n[1], "Star")))
print(count, "stars,", len(named), "named,", len(places), "constellations; without an article:", [c["name"] for c in places.values() if c["wiki"] == "Constellation"] + [n[1] for n in named if n[3] == "Star"])
print([(n[1], n[3]) for n in named if n[3] == n[1]][:12])
dump = lambda v: json.dumps(v, ensure_ascii=False, separators=(",", ":"))
pathlib.Path(__file__).resolve().parent.parent.joinpath("src/sky/SkyData.js").write_text(".pragma library\n\n// Made by tools/sky-data.py from d3-celestial, Copyright (c) 2015 Olaf Frohn, BSD\n// licence (src/sky/SkyData-LICENSE.txt). Places are right ascension and declination in\n// degrees, J2000.\n\n// For each star, brightest first: place, magnitude, B-V color.\nvar STARS = " + dump(flat) + "\n\n// Index in STARS / 4, name, constellation, Wikipedia article.\nvar NAMED = " + dump(named) + "\n\n// The lines run place to place.\nvar CONSTELLATIONS = " + dump(list(places.values())) + "\n")
