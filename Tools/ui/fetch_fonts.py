"""Fetches the three fonts of the UI canvas from Google Fonts and writes what the project keeps of them.

Source: only fonts.googleapis.com (the list) and fonts.gstatic.com (the files). Licence: SIL Open Font License 1.1 for
the three families (the user's permission of 2026-10-15; docs/pipeline/external-art.md). For each family the script
keeps the .ttf files in Art/UI/Fonts/<Family>/ and writes LICENSE.txt next to them from the font's own name table
(copyright, licence text and licence URL as the font carries them). It then checks that every file has the letters
Portuguese needs. Run it again to refresh; the editor import is Tools/unreal/ui_import_fonts.py.

  python Tools/ui/fetch_fonts.py
"""
import os
import re
import struct
import sys
import urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "Art", "UI", "Fonts")
FAMILIES = {
    "Teko": ("Teko:wght@500;600;700", {500: "Medium", 600: "SemiBold", 700: "Bold"}),
    "Barlow": ("Barlow:wght@400;500;600;700", {400: "Regular", 500: "Medium", 600: "SemiBold", 700: "Bold"}),
    "JetBrainsMono": ("JetBrains+Mono:wght@500;700", {500: "Medium", 700: "Bold"}),
}
NEEDED = "áàâãéêíóôõúüçÁÀÂÃÉÊÍÓÔÕÚÜÇºª"


def get(url):
    if not (url.startswith("https://fonts.googleapis.com/") or url.startswith("https://fonts.gstatic.com/")):
        raise SystemExit(f"not a Google Fonts address: {url}")
    with urllib.request.urlopen(url, timeout=60) as answer:
        return answer.read()


def tables(data):
    count = struct.unpack(">H", data[4:6])[0]
    found = {}
    for index in range(count):
        tag, _, offset, length = struct.unpack(">4sIII", data[12 + 16 * index:28 + 16 * index])
        found[tag.decode("latin-1")] = data[offset:offset + length]
    return found


def names(data):
    table = tables(data)["name"]
    _, count, strings = struct.unpack(">HHH", table[:6])
    found = {}
    for index in range(count):
        platform, _, _, name_id, length, offset = struct.unpack(">HHHHHH", table[6 + 12 * index:18 + 12 * index])
        raw = table[strings + offset:strings + offset + length]
        text = raw.decode("utf-16-be") if platform in (0, 3) else raw.decode("latin-1")
        found.setdefault(name_id, text)
    return found


def codepoints(data):
    table = tables(data)["cmap"]
    found = set()
    for index in range(struct.unpack(">H", table[2:4])[0]):
        _, _, offset = struct.unpack(">HHI", table[4 + 8 * index:12 + 8 * index])
        if struct.unpack(">H", table[offset:offset + 2])[0] != 4:
            continue
        seg = struct.unpack(">H", table[offset + 6:offset + 8])[0] // 2
        ends = struct.unpack(f">{seg}H", table[offset + 14:offset + 14 + 2 * seg])
        starts = struct.unpack(f">{seg}H", table[offset + 16 + 2 * seg:offset + 16 + 4 * seg])
        for start, end in zip(starts, ends):
            found.update(range(start, end + 1))
    return found


def main():
    problems = []
    for family, (query, weights) in FAMILIES.items():
        css = get(f"https://fonts.googleapis.com/css2?family={query}").decode("utf-8")
        faces = re.findall(r"font-weight:\s*(\d+);.*?url\((https://fonts\.gstatic\.com/[^)]+\.ttf)\)", css, re.S)
        folder = os.path.join(OUT, family)
        os.makedirs(folder, exist_ok=True)
        licence = None
        for weight, url in faces:
            data = get(url)
            path = os.path.join(folder, f"{family}-{weights[int(weight)]}.ttf")
            with open(path, "wb") as out:
                out.write(data)
            missing = [char for char in NEEDED if ord(char) not in codepoints(data)]
            if missing:
                problems.append(f"{os.path.basename(path)} lacks {''.join(missing)}")
            licence = licence or names(data)
            print(f"[PT] {os.path.basename(path)}: {len(data) // 1024} KB from {url}")
        if len(faces) != len(weights) or not licence:
            problems.append(f"{family}: {len(faces)} files, {len(weights)} expected")
            continue
        # Google Fonts serves the files without the licence's text (name id 13), only its URL (name id 14).
        if "OFL" not in licence.get(14, "") and "Open Font License" not in licence.get(13, ""):
            problems.append(f"{family}: the font does not name the Open Font License")
        with open(os.path.join(folder, "LICENSE.txt"), "w", encoding="utf-8", newline="\n") as out:
            out.write(f"{family}: downloaded from Google Fonts (fonts.gstatic.com) for TamerOnline.\n"
                      "What follows is what the font files themselves state (their name table).\n\n"
                      f"Copyright: {licence.get(0, '')}\n\nLicence URL: {licence.get(14, '')}\n\n"
                      "The licence is the SIL Open Font License 1.1. Its text is in ../OFL-1.1.txt: the standard text, kept with\n"
                      "the files as the licence asks (Google Fonts serves only the URL above, so it was not downloaded).\n")
    for problem in problems:
        print(f"[PT] ERROR: {problem}")
    print(f"[PT] RESULT: {'FAILED' if problems else 'OK'}")
    return 1 if problems else 0


sys.exit(main())
