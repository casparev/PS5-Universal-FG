#!/usr/bin/env bash
# Build the host test, or a PS5 backend archive using an existing pinned template and SDK.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
out="$root/build/lsfg-host"
if [[ $# != 0 && ( $# != 2 || $1 != --ps5-objects ) ]]; then
    echo "usage: $0 [--ps5-objects PINNED_TEMPLATE_DIR]" >&2
    exit 2
fi
mkdir -p "$out"
checkout() {
    local name=$1 url=$2 revision=$3 subtree=$4
    local dir="$out/$name"
    if [[ ! -d "$dir/.git" ]]; then
        git init -q "$dir"
        git -C "$dir" remote add origin "$url"
        git -C "$dir" sparse-checkout set "$subtree"
    fi
    [[ $(git -C "$dir" remote get-url origin) == "$url" ]]
    if ! git -C "$dir" cat-file -e "$revision^{commit}" 2>/dev/null; then
        git -C "$dir" fetch --no-tags --depth=1 --filter=blob:none origin "$revision"
    fi
    git -C "$dir" checkout --quiet --detach "$revision"
    [[ $(git -C "$dir" rev-parse HEAD) == "$revision" ]]
    [[ -z $(git -C "$dir" status --porcelain --untracked-files=all) ]]
}
checkout backend https://github.com/Swordpdf/ps5-mvfg.git 539b15eb988d03ecdd8a14791e70eae454975cdc third_party/lsfg-vk
checkout vma https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git c788c52156f3ef7bc7ab769cb03c110a53ac8fcb include
if [[ $# == 2 ]]; then
    template=$(cd "$2" && pwd)
    sdk="$template/.deps/native/ps5-payload-sdk"
    [[ $(git -C "$template" rev-parse HEAD) == 91179df760df1e6c6f2d4d172bc435319d79ff3c ]]
    [[ -z $(git -C "$template" status --porcelain --untracked-files=no) ]]
    [[ $(cat "$sdk/.ps5-sdk-revision") == 611893fc25ef3e138f5bc2c90d829d8b58174cd2 ]]
    export PATH="/usr/lib/llvm-18/bin:$PATH"
    flags=(-std=c++20 -O2 -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections
           -DVMA_STATIC_VULKAN_FUNCTIONS=0 -DVMA_DYNAMIC_VULKAN_FUNCTIONS=1 -DVMA_VULKAN_VERSION=1002000
           -isystem "$out/vma/include" -I"$template/ps5/third_party/volk" -I"$template/external" -include volk.h)
    # Construct a fresh archive so a failed compile cannot leave a partial output.
    temp=$(mktemp -d "$out/ps5-objects.XXXXXX")
    trap 'rm -rf -- "$temp"' EXIT
    for src in "$out/backend/third_party/lsfg-vk/"*.cpp "$root/tests/lsfg_backend/vma.cpp"; do
        object=$(basename "$src" .cpp).o
        "$sdk/bin/prospero-clang++" "${flags[@]}" -c "$src" -o "$temp/$object"
    done
    "$sdk/bin/prospero-clang++" "${flags[@]}" -fexceptions -DUFG_NATIVE_TITLE \
        -I"$out/backend/third_party/lsfg-vk" \
        -c "$root/native/lsfg_backend_fixture.cpp" -o "$temp/lsfg_backend_fixture.o"
    llvm-ar rcs "$temp/libufg_lsfg.a" "$temp/"*.o
    mv "$temp/libufg_lsfg.a" "$out/libufg_lsfg.a"
    sha256sum "$out/libufg_lsfg.a"
    exit 0
fi
cmake -S "$root/tests/lsfg_backend" -B "$out/bin" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release -DLSFG_DIR="$out/backend/third_party/lsfg-vk" -DVMA_DIR="$out/vma/include"
cmake --build "$out/bin" --parallel 4
