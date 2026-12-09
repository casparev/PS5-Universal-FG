#!/usr/bin/env bash
# Stage the private process-lifecycle diagnostic. No console access.
set -euo pipefail
[[ $# == 3 || $# == 4 ]] || { echo "usage: $0 PS5_VULKAN_DIR NATIVE_SDK STAGING_PARENT [PPSA99300|PPSA99302]" >&2; exit 2; }
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
vulkan=$(cd "$1" && pwd)
sdk=$(cd "$2" && pwd)
title=${4:-PPSA99300}
case "$title" in
    PPSA99300) probe=process_probe ;;
    PPSA99302) probe=lifecycle_probe ;;
    *) exit 2 ;;
esac
mkdir -p "$3"
parent=$(cd "$3" && pwd)
[[ $(git -C "$vulkan" rev-parse HEAD) == 7f492b4c6f67a4e8c8c67a4272cfeef22abea9cc ]]
[[ -z $(git -C "$vulkan" status --porcelain --untracked-files=no) ]]
[[ $(cat "$sdk/.ps5-sdk-revision") == 611893fc25ef3e138f5bc2c90d829d8b58174cd2 ]]
[[ ! -e "$parent/$title" ]]

export PATH="/usr/lib/llvm-18/bin:$PATH"
export CXX=clang++-18
bash "$vulkan/tools/rebuild-libc.sh"
(cd "$vulkan/runtime" && sha256sum --check --strict libc.prx.sha256)
tool="$vulkan/build/runtime-shim/ps5-native-tool"
native="$vulkan/tooling/native"
stage=$(mktemp -d "$parent/.ufg-process.XXXXXX")
trap 'rm -rf -- "$stage"' EXIT
app="$stage/$title"
mkdir -p "$app/sce_sys" "$app/sce_module"
"$sdk/bin/prospero-clang++" -std=c++20 -O2 -fno-exceptions -fno-rtti \
    -c "$native/app_crt.cpp" -o "$stage/crt.o"

link_executable() {
    local name=$1
    shift
    "$sdk/bin/prospero-clang" -std=gnu11 -O2 -DUFG_NATIVE_TITLE -I"$root/native" "$@" \
        -c "$root/native/ps5/$probe.c" -o "$stage/$name.o"
    "$sdk/bin/prospero-lld" -T "$native/ps5-pie.ld" --eh-frame-hdr \
        --version-script "$native/app-symbols.map" --exclude-libs=ALL -e _start \
        -o "$stage/$name.elf" "$stage/crt.o" "$stage/$name.o" "$sdk/target/lib/libps5platform.a" \
        --as-needed "$sdk/target/lib/libkernel.so" "$sdk/target/lib/libSceLibcInternal.so"
    "$tool" link --in "$stage/$name.elf" --out "$stage/$name-native.elf" \
        --stub-dir "$sdk/target/lib" --module-sdk 0x02000009 --companion-sdk 0x08050001 \
        --file-name "$name.elf"
}
link_executable eboot
"$tool" self --sign --in "$stage/eboot-native.elf" --out "$app/eboot.bin" --magic 0x1D3D154F
"$tool" self --inspect --file "$app/eboot.bin"
helper=()
if [[ $title == PPSA99300 ]]; then
    link_executable ufg-process-helper -DUFG_PROCESS_HELPER
    "$tool" self --sign --in "$stage/ufg-process-helper-native.elf" --out "$app/ufg-process-helper.self" --magic 0x1D3D154F
    "$tool" self --inspect --file "$app/ufg-process-helper.self"
    helper=(ufg-process-helper.self)
fi
cp "$vulkan/runtime/libc.prx" "$app/sce_module/libc.prx"
python3 "$root/tools/native_title_metadata.py" "$title" "$app/sce_sys/param.json"
python3 "$root/tools/ufg_make_icon.py" "$app/sce_sys/icon0.png"
bash "$vulkan/tools/validate-assets.sh" "$app/sce_sys"
{
    echo "UFG source revision: $(git -C "$root" rev-parse HEAD)"
    echo "PS5_Vulkan: $(git -C "$vulkan" rev-parse HEAD)"
    echo "PS5 SDK: $(cat "$sdk/.ps5-sdk-revision")"
} > "$app/BUILD_PROVENANCE.txt"
(cd "$app" && sha256sum eboot.bin "${helper[@]}" sce_sys/param.json sce_sys/icon0.png \
    sce_module/libc.prx BUILD_PROVENANCE.txt > SHA256SUMS && sha256sum -c SHA256SUMS)
mv -T -- "$app" "$parent/$title"
echo "UFG_PROCESS_PROBE_STAGED $parent/$title"
