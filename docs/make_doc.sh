#!/bin/bash
# Regenerates docs/QInkDoc.html (embedded in the app for Help) from the Markdown manual.
# Needs pandoc 2.19 or newer. Works from any directory.
set -e
cd "$(dirname "$0")"
pandoc QInkDoc.md \
  --from gfm --standalone --embed-resources \
  --resource-path=. \
  --metadata pagetitle=QInk \
  --output QInkDoc.html
