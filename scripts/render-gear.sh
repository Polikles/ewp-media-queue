#!/usr/bin/env bash
# Render the original transparent EwP gear at the actual button sizes.
set -euo pipefail
cd "$(dirname "$0")/../ytdlp-interface/brand"
work=$(mktemp -d)
trap 'rm -f "$work/button.svg"; rmdir "$work"' EXIT
# Apply the foreground color to the alpha channel without a backing plate.
cat >"$work/button.svg" <<SVG
<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="512" height="512" viewBox="0 0 512 512">
  <defs>
    <filter id="foreground" color-interpolation-filters="sRGB">
      <feFlood flood-color="#a8d7e6" result="ink"/>
      <feComposite in="ink" in2="SourceAlpha" operator="in"/>
    </filter>
  </defs>
  <image x="-49" y="-49" width="610" height="610" filter="url(#foreground)" xlink:href="data:image/svg+xml;base64,$(base64 -w0 gear.svg)"/>
</svg>
SVG
for size in 20 25 30 35 40 50 60; do
    gdk-pixbuf-thumbnailer -s "$size" "$work/button.svg" "settings-$size.png"
    gdk-pixbuf-thumbnailer -s "$size" gear.svg "settings-light-$size.png"
done
