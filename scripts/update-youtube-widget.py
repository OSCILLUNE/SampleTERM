#!/usr/bin/env python3
"""Refresh the same three OSCILLUNE videos in the README and GitHub Pages."""
import argparse
from html import escape
from pathlib import Path
import re
from urllib.request import urlopen
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
CHANNEL = "https://www.youtube.com/@oscillune"
FEED = "https://www.youtube.com/feeds/videos.xml?channel_id=UCNfdo7Gn4oZmSNviGmJgXYg"
NS = {"atom": "http://www.w3.org/2005/Atom", "yt": "http://www.youtube.com/xml/schemas/2015"}
START = "<!-- YT-WIDGET:START -->"
END = "<!-- YT-WIDGET:END -->"


def render(entries):
    cells, cards = [], []
    for video_id, name in entries:
        title = escape(name)
        watch = f"https://www.youtube.com/watch?v={video_id}"
        thumb = f"https://i.ytimg.com/vi/{video_id}/hqdefault.jpg"
        cells.append(
            f'<td align="center"><a href="{watch}"><img src="{thumb}" alt="" width="180"><br>'
            f'<sub>{title}</sub></a></td>'
        )
        cards.append(
            f'      <a class="video-card" href="{watch}"><img src="{thumb}" width="480" height="360" '
            f'loading="lazy" decoding="async" alt=""><span>{title}</span></a>'
        )
    md = "\n".join(["## Latest videos", "", f"[OSCILLUNE on YouTube]({CHANNEL})", "", "<table><tr>", *cells, "</tr></table>"])
    html = "\n".join([
        '  <section id="videos" class="section" aria-labelledby="videos-title">',
        '    <p class="eyebrow">05 / ON YOUTUBE</p>',
        '    <h2 id="videos-title">Latest videos.</h2>',
        '    <div class="video-grid">',
        *cards,
        '    </div>',
        f'    <a class="text-link" href="{CHANNEL}">OSCILLUNE on YouTube ↗</a>',
        '  </section>',
    ])
    return md, html


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--feed", type=Path, help="Use a local RSS file for offline tests.")
    args = parser.parse_args()
    if args.feed:
        feed = ET.parse(args.feed).getroot()
    else:
        with urlopen(FEED, timeout=25) as response:
            feed = ET.parse(response).getroot()
    entries = [
        (entry.findtext("yt:videoId", "", NS), entry.findtext("atom:title", "", NS).strip())
        for entry in feed.findall("atom:entry", NS)[:3]
    ]
    if len({video_id for video_id, _ in entries}) != 3 or not all(
        re.fullmatch(r"[A-Za-z0-9_-]{11}", video_id) and title for video_id, title in entries
    ):
        raise SystemExit("Expected three valid and distinct videos; no files changed.")
    pending = []
    for path, block in zip((ROOT / "README.md", ROOT / "docs/index.html"), render(entries)):
        original = path.read_text(encoding="utf-8")
        if original.count(START) != 1 or original.count(END) != 1 or original.index(START) > original.index(END):
            raise SystemExit(f"Invalid widget markers in {path}; no files changed.")
        updated = original[:original.index(START)] + f"{START}\n{block}\n{END}" + original[original.index(END) + len(END):]
        if updated != original:
            pending.append((path, updated))
    for path, updated in pending:
        path.write_text(updated, encoding="utf-8")


if __name__ == "__main__":
    main()
