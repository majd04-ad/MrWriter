#!/bin/bash
# Regenerates docs/QInkDoc.html (embedded in the app for Help) from the Markdown manual.
# Needs pandoc. Works from any directory. The pictures of icons stay links to artwork/toolbar/:
# QInk's Help shows the icons QInk shows in their place (src/app/ui/helpbrowser.h).
set -e
cd "$(dirname "$0")"
pandoc QInkDoc.md \
  --from gfm --standalone \
  --metadata pagetitle=QInk \
  --output QInkDoc.html
