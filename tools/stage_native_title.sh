#!/usr/bin/env bash
# Local staging only: does not publish, install, or launch any title.
set -euo pipefail
[[ $# == 5 ]] || {
    echo "usage: $0 PS5_VULKAN_DIR NATIVE_SDK OBJECT_DIR CHECKED_TITLE_ID STAGING_PARENT" >&2
    exit 2
}
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
vulkan=$(cd "$1" && pwd)
sdk=$(cd "$2" && pwd)
objects=$(cd "$3" && pwd)
title=$4
[[ $title =~ ^PPSA99[0-9]{3}$ ]]
mkdir -p "$5"
parent=$(cd "$5" && pwd)
[[ $(git -C "$vulkan" rev-parse HEAD) == 7f492b4c6f67a4e8c8c67a4272cfeef22abea9cc ]]
[[ -z $(git -C "$vulkan" status --porcelain --untracked-files=no) ]]
[[ $(cat "$sdk/.ps5-sdk-revision") == 611893fc25ef3e138f5bc2c90d829d8b58174cd2 ]]
[[ ! -e "$parent/$title" ]]
# Repeat the verified link step rather than accepting an arbitrary ELF.
bash "$root/tools/check_native_link.sh" "$vulkan" "$sdk" "$objects"
sha256sum --check "$objects/link-checksums.txt"
stage=$(mktemp -d "$parent/.ufg-stage.XXXXXX")
trap 'rm -rf -- "$stage"' EXIT
app="$stage/$title"
mkdir -p "$app/sce_sys" "$app/sce_module" "$app/shaders/glsl/ufg"
python3 "$root/tools/native_title_metadata.py" "$title" "$app/sce_sys/param.json"
python3 "$root/tools/ufg_make_icon.py" "$app/sce_sys/icon0.png"
bash "$vulkan/tools/validate-assets.sh" "$app/sce_sys"
# The upstream clean-room runtime rebuild verifies deterministic hashes.
export PATH="/usr/lib/llvm-18/bin:$PATH"
export CXX=clang++-18
bash "$vulkan/tools/rebuild-libc.sh"
tool="$vulkan/build/runtime-shim/ps5-native-tool"
[[ -x $tool ]]
(cd "$vulkan/runtime" && sha256sum --check --strict libc.prx.sha256)
# Use the upstream title converter with the same imports as the checked link.
"$tool" link --in "$objects/link/ufg-native.elf" --out "$stage/eboot.elf" \
    --stub-dir "$sdk/target/lib" --stub "$objects/link/libSceAgc.so" \
    --stub "$objects/link/libSceAgcDriver.so" --module-sdk 0x02000009 \
    --companion-sdk 0x08050001 --file-name eboot.elf
"$tool" self --sign --in "$stage/eboot.elf" --out "$app/eboot.bin" --magic 0x1D3D154F
cp "$vulkan/runtime/libc.prx" "$app/sce_module/libc.prx"
cp "$objects/midpoint.spv" "$app/shaders/glsl/ufg/midpoint.spv"
for format in rgba8 r8 rgba16f r32f fp16; do
    cp "$objects/validation_$format.spv" "$app/shaders/glsl/ufg/"
done
"$tool" self --inspect --file "$app/eboot.bin"
"$tool" self --inspect --file "$app/sce_module/libc.prx"
{
    echo "UFG source revision: $(git -C "$root" rev-parse HEAD)"
    echo "UFG working tree changes (if any):"
    git -C "$root" status --porcelain --untracked-files=no
    echo "PS5_Vulkan: $(git -C "$vulkan" rev-parse HEAD)"
    cat "$objects/PROVENANCE.txt"
    cat "$vulkan/.deps/native/radv-release/PROVENANCE.txt"
    echo "Local staging only. No hardware verification or source/licence distribution audit."
} > "$app/BUILD_PROVENANCE.txt"
(cd "$app" && sha256sum eboot.bin sce_sys/param.json sce_sys/icon0.png sce_module/libc.prx shaders/glsl/ufg/*.spv BUILD_PROVENANCE.txt > SHA256SUMS && sha256sum -c SHA256SUMS)
[[ ! -e "$parent/$title" ]]
mv -T -- "$app" "$parent/$title"
echo "UFG_NATIVE_STAGED_LOCAL_ONLY $parent/$title"
echo "Do not publish or install: source/licence, title ID availability and hardware gates outstanding."
