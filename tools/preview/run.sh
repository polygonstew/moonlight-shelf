#!/bin/sh
# Usage: tools/preview/run.sh   -> writes docs/screenshots/*.png
# Needs Docker (the moonlight-ps4-builder image) and Python with Pillow.
# Covers come from tools/covers/make_covers.py (already in tools/preview/covers).
set -e
root=$(cd "$(dirname "$0")/../.." && pwd)
work=$(mktemp -d)
printf 'FROM moonlight-ps4-builder\nRUN apt-get update && apt-get install -y libfreetype-dev pkg-config\n' |
    docker build -q -t moonlight-shelf-preview - >/dev/null
docker run --rm -v "$root:/src:ro" -v "$root/pkg_template/assets:/app0/assets:ro" -v "$work:/work" \
    moonlight-shelf-preview sh -c 'clang++ -std=c++17 -O2 -I/src/tools/preview/stub -I/src/src -I/src/src/ui \
    -idirafter /opt/OpenOrbis/PS4Toolchain/include $(pkg-config --cflags freetype2) \
    /src/tools/preview/preview.cpp /src/src/ui/ShelfRenderer.cpp /src/src/ui/HostGridRenderer.cpp /src/src/ui/ShelfDraw.cpp /src/src/ui/UiRenderPrimitives.cpp \
    /src/src/platform/ps4/UiCompositor.cpp /src/src/platform/ps4/FontRasterizer.cpp \
    /src/src/platform/ps4/PngCpuDecode.cpp $(pkg-config --libs freetype2) -o /tmp/preview &&
    /tmp/preview /src/tools/preview/covers /work >/dev/null && chmod 666 /work/*.ppm'
for f in "$work"/*.ppm; do
    n=$(basename "$f" .ppm)
    python3 -I -c 'import sys;from PIL import Image;Image.open(sys.argv[1]).save(sys.argv[2])' \
        "$f" "$root/docs/screenshots/$n.png"
done
cd "$root/docs/screenshots"
magick montage theme-moonset.png theme-midnight.png theme-synthwave.png theme-aurora.png \
    theme-ember.png theme-mono.png -tile 3x2 -geometry 640x360+4+4 -background '#0b0918' themes.png
rm -f theme-*.png
rm -rf "$work"
echo "wrote docs/screenshots/"
