#!/usr/bin/env python3
"""release_link.py: the GitHub address that opens a new release with its tag, title and text filled in from VERSION and
docs/releases/X.Y.Z.md; the owner adds the files there and publishes (docs/PORT.md §0.10)."""
import os
from urllib.parse import urlencode
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
v = open("VERSION").read().strip()
print("https://github.com/afsenovilla/2Tombi2Decomp/releases/new?" + urlencode(
    {"tag": "v" + v, "target": "master", "title": "Tomba! 2 port " + v.replace("-", " "), "prerelease": int("-" in v), "body": open("docs/releases/%s.md" % v).read()}))
