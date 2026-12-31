#!/bin/sh
# A Photoshop file becomes a PNG inside the sandbox, and a broken one an error.
set -eu
for program in bwrap magick; do
	command -v "$program" >/dev/null || exit 77
done
# builders and containers often forbid the namespaces of the sandbox
bwrap --unshare-all --ro-bind / / true 2>/dev/null || exit 77

directory=$(mktemp -d)
trap 'rm -r "$directory"' EXIT
magick -size 400x200 xc:red "$directory/photo.psd"
"$1" "$directory/photo.psd" "$directory/photo.png" 128
[ "$(magick identify -format '%m %wx%h' "$directory/photo.png")" = 'PNG 128x64' ]
[ "$(magick "$directory/photo.png" -format '%[hex:p{64,32}]' info: | cut -c1-6)" = FF0000 ]

echo broken >"$directory/broken.psd"
! "$1" "$directory/broken.psd" "$directory/broken.png" 128 2>/dev/null
