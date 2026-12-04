#!/bin/bash
# Regenerates docs/MrWriterDoc.html (embedded in the app for Help) from the Markdown manual.
# Needs pandoc 2.19 or newer. Works from any directory.
set -e
cd "$(dirname "$0")"
pandoc MrWriterDoc.md \
  --from gfm --standalone --embed-resources \
  --resource-path=. \
  --metadata pagetitle=MrWriter \
  --output MrWriterDoc.html
