#!/bin/zsh
# Render the dash's startup animation on the Mac, from the real sketch code.
# Usage: tools/boot_preview.sh [output-folder] [fps]
# Writes boot_animation.gif, a few keyframe PNGs and title_screen.png (the
# connection screen's chrome title) to the output folder
# (default: tools/preview_out). Needs clang++ and ffmpeg (Homebrew).
set -e
HERE="${0:A:h}"
SRC="${BOOTANIM_SRC:-$HERE/../FourRunnerDash/FourRunnerDash.ino}"
OUT="${1:-$HERE/preview_out}"
FPS="${2:-30}"
BUILD=$(mktemp -d)
trap 'rm -rf "$BUILD"' EXIT
awk '/BOOTANIM_CORE_BEGIN/,/BOOTANIM_CORE_END/' "$SRC" > "$BUILD/core.inc"
[[ -s "$BUILD/core.inc" ]] || { echo "No BOOTANIM_CORE block in $SRC"; exit 1; }
cp "$HERE/boot_preview.cpp" "$BUILD/"
FONT=$(find ~/.arduino-fourrunner/user/libraries -name glcdfont.h | head -1)
[[ -n "$FONT" ]] || { echo "glcdfont.h (GFX Library for Arduino) not found"; exit 1; }
cp "$FONT" "$BUILD/"
c++ -std=c++17 -O2 -Wall -Wextra -o "$BUILD/preview" "$BUILD/boot_preview.cpp"
mkdir -p "$BUILD/frames" "$OUT"
"$BUILD/preview" "$BUILD/frames" "$FPS"
ffmpeg -loglevel error -y -framerate "$FPS" -i "$BUILD/frames/f%04d.ppm" \
  -vf "scale=640:480:flags=neighbor,split[a][b];[a]palettegen=max_colors=128[p];[b][p]paletteuse=dither=none" \
  "$OUT/boot_animation.gif"
ffmpeg -loglevel error -y -i "$BUILD/frames/f9999.ppm" -vf "scale=640:480:flags=neighbor" "$OUT/title_screen.png"
rm "$BUILD/frames/f9999.ppm"
N=$(ls "$BUILD/frames" | wc -l | tr -d ' ')
for pct in 15 35 52 70 85 100; do
  i=$(( (N - 1) * pct / 100 ))
  ffmpeg -loglevel error -y -i "$BUILD/frames/$(printf 'f%04d.ppm' $i)" -vf "scale=640:480:flags=neighbor" "$OUT/key_${pct}.png"
done
echo "Preview written to $OUT"
