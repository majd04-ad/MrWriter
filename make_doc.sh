#!/bin/bash
# Regenerates documentation/MrWriterDoc.html (embedded in the app for Help) from the Markdown manual.
# Needs pandoc 2.19 or newer. Run from the repository root.
set -e
pandoc documentation/MrWriterDoc.md \
  --from gfm --standalone --embed-resources \
  --resource-path=documentation \
  --metadata pagetitle=MrWriter \
  --output documentation/MrWriterDoc.html
