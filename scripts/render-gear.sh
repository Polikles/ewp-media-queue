#!/usr/bin/env bash
# Render the original transparent EwP gear at the actual button sizes.
set -euo pipefail
cd "$(dirname "$0")/../ytdlp-interface/brand"
work=$(mktemp -d)
trap 'rm -f "$work/button.svg" "$work/wait.svg"; rmdir "$work"' EXIT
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

# Rasterize 72 positions of the credited transparent gear, keeping the small
# center ring aligned. Use a single embedded sheet for smooth offline playback.
{
    echo '<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="864" height="768" viewBox="0 0 864 768">'
    echo '<defs><filter id="tint" color-interpolation-filters="sRGB"><feFlood flood-color="#50bf97" result="ink"/><feComposite in="ink" in2="SourceAlpha" operator="in"/></filter>'
    echo "<image id=\"gear\" width=\"96\" height=\"96\" filter=\"url(#tint)\" xlink:href=\"data:image/svg+xml;base64,$(base64 -w0 gear.svg)\"/></defs>"
    for ((frame=0; frame<72; ++frame)); do
        printf '<use xlink:href="#gear" transform="translate(%d,%d) rotate(%d,48,48)"/>\n' "$((frame%9*96))" "$((frame/9*96))" "$((frame*5))"
    done
    echo '</svg>'
} >"$work/wait.svg"
gdk-pixbuf-thumbnailer -s 864 "$work/wait.svg" wait-gear.png
