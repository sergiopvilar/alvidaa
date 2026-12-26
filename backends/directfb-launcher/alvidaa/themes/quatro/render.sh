#!/bin/sh
# Re-render the Quatro theme PNGs from their SVG sources (needs rsvg-convert).
# The wordmarks use Inter, taken from the repo's pinned InterVariable.ttf.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
fonts=$(cd "$here/../../../../../tools/launcher-host/third-party/free-my-tv/upstream/fonts" && pwd)
conf=$(mktemp)
trap 'rm -f "$conf"' EXIT
printf '<?xml version="1.0"?><fontconfig><dir>%s</dir><cachedir>%s</cachedir></fontconfig>\n' "$fonts" "${TMPDIR:-/tmp}/quatro-fc" > "$conf"
for svg in "$here"/*.svg; do
  FONTCONFIG_FILE="$conf" rsvg-convert "$svg" -o "${svg%.svg}.png"
done
