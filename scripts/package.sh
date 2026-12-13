#!/usr/bin/env bash
set -euo pipefail

repo_root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
dist_dir="$repo_root/dist"

"$repo_root/scripts/build.sh" Release
mkdir -p -- "$dist_dir"

stage_dir=$(mktemp -d "$repo_root/build/package.XXXXXX")
trap 'rm -f -- "$stage_dir/AwesomeEpoch/version.dll" "$stage_dir/AwesomeEpoch/AwesomeWotlkLib.dll" "$stage_dir/AwesomeEpoch/skia.dll" "$stage_dir/AwesomeEpoch/LICENSE" "$stage_dir/AwesomeEpoch/LICENSES/FreeType.txt" "$stage_dir/AwesomeEpoch/LICENSES/LuaJIT-COPYRIGHT" "$stage_dir/AwesomeEpoch/LICENSES/MinHook.txt" "$stage_dir/AwesomeEpoch/LICENSES/asmjit.md" "$stage_dir/AwesomeEpoch/LICENSES/bcdec.txt" "$stage_dir/AwesomeEpoch/LICENSES/msdfgen.txt" "$stage_dir/AwesomeEpoch/LICENSES/stb.txt" "$stage_dir/AwesomeEpoch/LICENSES/unordered_dense.txt" "$stage_dir/AwesomeEpoch/Fonts_AwesomeWotLK/README.txt"; rmdir -- "$stage_dir/AwesomeEpoch/Fonts_AwesomeWotLK" "$stage_dir/AwesomeEpoch/LICENSES" "$stage_dir/AwesomeEpoch" "$stage_dir"' EXIT

mkdir -p -- "$stage_dir/AwesomeEpoch/Fonts_AwesomeWotLK" "$stage_dir/AwesomeEpoch/LICENSES"
cp -- "$repo_root/build/Release/version.dll" "$stage_dir/AwesomeEpoch/version.dll"
cp -- "$repo_root/build/Release/AwesomeWotlkLib.dll" "$stage_dir/AwesomeEpoch/AwesomeWotlkLib.dll"
cp -- "$repo_root/build/Release/skia.dll" "$stage_dir/AwesomeEpoch/skia.dll"
cp -- "$repo_root/LICENSE" "$stage_dir/AwesomeEpoch/LICENSE"
cp -- "$repo_root/deps/freetype-2.14.3/LICENSE.TXT" "$stage_dir/AwesomeEpoch/LICENSES/FreeType.txt"
cp -- "$repo_root/deps/luajit/COPYRIGHT" "$stage_dir/AwesomeEpoch/LICENSES/LuaJIT-COPYRIGHT"
cp -- "$repo_root/tools/hookkit/MinHook/LICENSE.txt" "$stage_dir/AwesomeEpoch/LICENSES/MinHook.txt"
cp -- "$repo_root/tools/hookkit/asmjit/LICENSE.md" "$stage_dir/AwesomeEpoch/LICENSES/asmjit.md"
cp -- "$repo_root/tools/blpcodec/deps/bcdec/LICENSE" "$stage_dir/AwesomeEpoch/LICENSES/bcdec.txt"
cp -- "$repo_root/deps/msdfgen/LICENSE.txt" "$stage_dir/AwesomeEpoch/LICENSES/msdfgen.txt"
cp -- "$repo_root/tools/blpcodec/deps/stb/LICENSE" "$stage_dir/AwesomeEpoch/LICENSES/stb.txt"
cp -- "$repo_root/deps/unordered_dense/LICENSE" "$stage_dir/AwesomeEpoch/LICENSES/unordered_dense.txt"
printf '%s\n' 'Put custom .ttf/.otf fonts here for the MSDF vector-font pipeline (MSDFMode).' \
    > "$stage_dir/AwesomeEpoch/Fonts_AwesomeWotLK/README.txt"

rm -f -- "$dist_dir/AwesomeEpoch.zip" "$dist_dir/Addons.zip"
(
    cd -- "$stage_dir/AwesomeEpoch"
    zip -rq "$dist_dir/AwesomeEpoch.zip" \
        version.dll AwesomeWotlkLib.dll skia.dll LICENSE LICENSES Fonts_AwesomeWotLK
)
(
    cd -- "$repo_root/addons"
    zip -rq "$dist_dir/Addons.zip" AwesomeEpochManager Flash AwesomeCVar DynamicCam
)
zip -q -j "$dist_dir/Addons.zip" "$repo_root/LICENSE"

unzip -l "$dist_dir/AwesomeEpoch.zip"
unzip -l "$dist_dir/Addons.zip"
