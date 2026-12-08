#!/usr/bin/env bash
# Compile relocatable objects only; never install or launch anything.
set -euo pipefail
if [[ $# != 3 ]]; then
    echo "usage: $0 PINNED_TEMPLATE_DIR PINNED_SDK_DIR OUTPUT_DIR" >&2
    exit 2
fi
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
template=$(cd "$1" && pwd)
sdk=$(cd "$2" && pwd)
mkdir -p "$3"
out=$(cd "$3" && pwd)
template_rev=91179df760df1e6c6f2d4d172bc435319d79ff3c
sdk_rev=611893fc25ef3e138f5bc2c90d829d8b58174cd2
[[ $(git -C "$template" rev-parse HEAD) == "$template_rev" ]]
[[ -z $(git -C "$template" status --porcelain --untracked-files=no) ]]
[[ $(cat "$sdk/.ps5-sdk-revision") == "$sdk_rev" ]]
cc="$sdk/bin/prospero-clang"
volk="$template/ps5/third_party/volk"
flags=(-std=c11 -O2 -ffunction-sections -fdata-sections -fno-omit-frame-pointer
       -DUFG_USE_VOLK -DUFG_NO_MAIN -DUFG_NATIVE_TITLE
       -I"$root/native" -I"$root/native/ps5" -I"$volk"
       -I"$template/external" -I"$template/ps5/src")
"$cc" "${flags[@]}" -c "$root/native/vulkan_midpoint.c" -o "$out/midpoint.o"
"$cc" "${flags[@]}" -c "$root/native/probe.c" -o "$out/probe.o"
"$cc" "${flags[@]}" -c "$root/native/ps5/title_main.c" -o "$out/title_main.o"
"$cc" "${flags[@]}" -c "$root/native/ps5/videoout_trace.c" -o "$out/videoout_trace.o"
"$cc" "${flags[@]}" -c "$volk/volk.c" -o "$out/volk.o"
"$cc" "${flags[@]}" -c "$template/ps5/src/platform.c" -o "$out/platform.o"
glslangValidator -V "$root/native/shaders/midpoint.comp" -o "$out/midpoint.spv"
"$cc" "${flags[@]}" -c "$root/native/lsfg_shader_validation.c" -o "$out/validation.o"
for format in rgba8 r8 rgba16f r32f fp16; do
    defines=(-DIMAGE_FORMAT="$format")
    if [[ $format == fp16 ]]; then defines=(-DIMAGE_FORMAT=rgba8 -DTEST_FP16=1); fi
    glslangValidator -V --target-env vulkan1.2 "${defines[@]}" "$root/native/shaders/lsfg_validation.comp" -o "$out/validation_$format.spv"
    spirv-val --target-env vulkan1.2 "$out/validation_$format.spv"
done
for object in validation midpoint probe title_main videoout_trace volk platform; do
    readelf -h "$out/$object.o"
    readelf -h "$out/$object.o" | grep -q 'REL (Relocatable file)'
done
printf 'template=%s\nsdk=%s\nstatus=objects_only_not_linked_not_installable\n' "$template_rev" "$sdk_rev" > "$out/PROVENANCE.txt"
bash "$root/tools/build_lsfg_backend.sh" --ps5-objects "$template"
cp "$root/build/lsfg-host/libufg_lsfg.a" "$out/"
echo UFG_NATIVE_OBJECTS_OK
