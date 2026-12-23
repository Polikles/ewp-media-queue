#!/usr/bin/env bash
# Run in WSL with the Ubuntu gdk-pixbuf and librsvg loaders.
set -euo pipefail
cd "$(dirname "$0")/../ytdlp-interface/brand"
work=$(mktemp -d)
trap 'rm -f "$work/button.svg"; rmdir "$work"' EXIT
# Preserve the original artwork. The light surface belongs to the button.
cat >"$work/button.svg" <<SVG
<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="512" height="512" viewBox="0 0 512 512">
  <circle cx="256" cy="256" r="248" fill="#f5f2e9"/>
  <image width="512" height="512" xlink:href="data:image/svg+xml;base64,$(base64 -w0 gear.svg)"/>
</svg>
SVG
for size in 20 25 30 35 40 50 60; do
    gdk-pixbuf-thumbnailer -s "$size" "$work/button.svg" "settings-$size.png"
done
