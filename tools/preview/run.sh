#!/bin/sh
# Usage: tools/preview/run.sh   -> writes docs/screenshots/{library,empty}.png
# Needs Docker (the moonlight-ps4-builder image) and Python with Pillow.
set -e
root=$(cd "$(dirname "$0")/../.." && pwd)
work=$(mktemp -d)
python3 -I "$root/tools/preview/art.py" "$work" "$root/pkg_template/assets/fonts/NotoSans-Regular.ttf"
printf 'FROM moonlight-ps4-builder\nRUN apt-get update && apt-get install -y libfreetype-dev pkg-config\n' |
    docker build -q -t moonlight-shelf-preview - >/dev/null
docker run --rm -v "$root:/src:ro" -v "$root/pkg_template/assets:/app0/assets:ro" -v "$work:/work" \
    moonlight-shelf-preview sh -c 'clang++ -std=c++17 -I/src/tools/preview/stub -I/src/src -I/src/src/ui \
    -idirafter /opt/OpenOrbis/PS4Toolchain/include $(pkg-config --cflags freetype2) \
    /src/tools/preview/preview.cpp /src/src/ui/AppGridRenderer.cpp /src/src/ui/UiRenderPrimitives.cpp \
    /src/src/platform/ps4/UiCompositor.cpp /src/src/platform/ps4/FontRasterizer.cpp \
    /src/src/platform/ps4/PngCpuDecode.cpp $(pkg-config --libs freetype2) -o /tmp/preview && /tmp/preview /work /work &&
    chmod 666 /work/*.ppm'
for n in library empty; do
    python3 -I -c 'import sys;from PIL import Image;Image.open(sys.argv[1]).save(sys.argv[2])' \
        "$work/$n.ppm" "$root/docs/screenshots/$n.png"
done
rm -rf "$work"
echo "wrote docs/screenshots/library.png and empty.png"
