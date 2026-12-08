#!/usr/bin/env bash
# Link check for the standalone native compute diagnostic; no deployment.
set -euo pipefail
[[ $# == 3 ]] || { echo "usage: $0 PS5_VULKAN_DIR NATIVE_SDK OBJECT_DIR" >&2; exit 2; }
vulkan=$(cd "$1" && pwd)
sdk=$(cd "$2" && pwd)
out=$(cd "$3" && pwd)
vulkan_rev=7f492b4c6f67a4e8c8c67a4272cfeef22abea9cc
mesa_rev=1ba9874f478657ccf6da72ce55f0260164cc0bd0
radv_sdk_rev=b83202be73e930050e00de0f1b4d9ec46c0391bf
title_sdk_rev=611893fc25ef3e138f5bc2c90d829d8b58174cd2
[[ $(git -C "$vulkan" rev-parse HEAD) == "$vulkan_rev" ]]
[[ $(cat "$sdk/.ps5-sdk-revision") == "$title_sdk_rev" ]]
archive="$vulkan/.deps/native/radv-release/lib/libvulkan_radeon.ps5.a"
prov="$vulkan/.deps/native/radv-release/PROVENANCE.txt"
grep -Fxq "revision: $mesa_rev" "$prov"
grep -Fxq "sdk: $radv_sdk_rev" "$prov"
digest=$(sed -n 's/^archive sha256: //p' "$prov")
[[ $digest =~ ^[0-9a-f]{64}$ ]]
printf '%s  %s\n' "$digest" "$archive" | sha256sum --check
mkdir -p "$out/link"
export PS5_PAYLOAD_SDK="$sdk"
export PS5_CLANG=clang-18
cc="$sdk/bin/prospero-clang"
cxx="$sdk/bin/prospero-clang++"
"$cxx" -std=c++20 -O2 -fno-exceptions -fno-rtti -c "$vulkan/tooling/native/app_crt.cpp" -o "$out/link/crt.o"
for pair in "libSceAgc agc_canary_link_stub.c" "libSceAgcDriver agc_driver_canary_link_stub.c"; do
    read -r lib stub <<< "$pair"
    "$cc" -std=c11 -O2 -fPIC -c "$vulkan/vendor/ps5/sdk/stubs/$stub" -o "$out/link/$lib.o"
    "$sdk/bin/prospero-lld" --shared -soname "$lib.prx" -o "$out/link/$lib.so" "$out/link/$lib.o"
done
# Use the upstream link recipe, not a local replacement for the driver.
source "$vulkan/tools/radv-link.sh"
radv_link_recipe "$vulkan" "$sdk" "$archive"
objects=()
for name in title_main midpoint validation probe volk platform videoout_trace; do
    [[ -s "$out/$name.o" ]]
    objects+=("$out/$name.o")
done
[[ -s "$out/libufg_lsfg.a" ]]
objects+=("$out/libufg_lsfg.a")
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
link_title() {
    "$sdk/bin/prospero-lld" "${radv_linker_script[@]}" --eh-frame-hdr "${radv_link_flags[@]}" \
        --wrap=sceVideoOutOpen --wrap=sceVideoOutSubmitFlip \
        --version-script "$vulkan/tooling/native/app-symbols.map" --exclude-libs=ALL \
        -e _start -o "$1" "$out/link/crt.o" "${objects[@]}" "${@:2}" \
        "$out/link/libSceAgc.so" "$out/link/libSceAgcDriver.so" \
        "${radv_link_inputs[@]}" --as-needed "$sdk"/target/lib/*.so
}
link_title "$out/link/provisional.elf"
readelf --dyn-syms -W "$out/link/provisional.elf" > "$out/link-before-dynsym.txt"
python3 "$root/tools/mesa_weak_dispatch.py" "$out/link-before-dynsym.txt" \
    "$vulkan/.deps/work/radv-build-ps5-release" "$out/link/optional-dispatch.S" "$out/link-optional-dispatch.txt"
"$cc" -c "$out/link/optional-dispatch.S" -o "$out/link/optional-dispatch.o"
link_title "$out/link/ufg-native.elf" "$out/link/optional-dispatch.o"
readelf --dyn-syms -W "$out/link/ufg-native.elf" > "$out/link-after-dynsym.txt"
python3 "$root/tools/mesa_weak_dispatch.py" "$out/link-before-dynsym.txt" \
    "$vulkan/.deps/work/radv-build-ps5-release" "$out/link/optional-dispatch.S" "$out/link-optional-dispatch.txt" \
    --after "$out/link-after-dynsym.txt"
# Verify ELF and report the dynamic imports. No console container or installable artifact yet.
readelf -h "$out/link/ufg-native.elf" | tee "$out/link-header.txt"
readelf -d "$out/link/ufg-native.elf" > "$out/link-dynamic.txt"
readelf -Ws "$out/link/ufg-native.elf" > "$out/link-symbols.txt"
# Refuse unresolved dynamic imports that are absent from actual title modules.
imports=$(comm -23 \
    <(readelf --dyn-syms -W "$out/link/ufg-native.elf" | awk '$7=="UND" && NF>=8 {sub(/@.*/, "", $8); print $8}' | sort -u) \
    <(for library in "$sdk"/target/lib/*.so "$out/link/libSceAgc.so" "$out/link/libSceAgcDriver.so"; do
        case ${library##*/} in libkernel_sys.so|libScePosixForWebKit.so) continue;; esac
        "$sdk/bin/llvm-nm" -D --defined-only "$library" | awk '{print $NF}'
      done | sort -u))
if [[ -n $imports ]]; then
    printf 'Unresolved native imports: %s\n' "$imports" >&2
    exit 2
fi
printf 'UFG_NATIVE_LINK_OK (not packaged, not hardware tested)\n'
sha256sum "$out/link/ufg-native.elf" "$out/midpoint.spv" > "$out/link-checksums.txt"
