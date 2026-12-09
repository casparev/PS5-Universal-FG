#!/usr/bin/env bash
# Prepare a private, owner-only test artifact and its source/provenance archive.
# Do not install on the console or create a public release.
set -euo pipefail
[[ $# == 3 ]] || { echo "usage: $0 UPSTREAM_PARENT STAGED_TITLE OUTPUT_DIR" >&2; exit 2; }
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
upstream=$(cd "$1" && pwd)
app=$(cd "$2" && pwd)
mkdir -p "$3"
out=$(cd "$3" && pwd)
title=${app##*/}
[[ $title =~ ^PPSA99(2(7[6-9]|8[0-9]|9[0-9])|300|302)$ ]]
package="PS5-UFG-${title}.zip"
[[ ! -e "$out/$package" ]]
[[ ! -e "$out/PS5-UFG-corresponding-source.tar.gz" ]]
(cd "$app" && sha256sum --check SHA256SUMS)
[[ -z $(git -C "$root" status --porcelain --untracked-files=no) ]]
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
source="$scratch/source"
mkdir -p "$source" "$app/licenses"
# Exact checked-out source plus both SDK revisions.
archive() {
    local path=$1 revision=$2 name=$3
    shift 3
    git -C "$path" cat-file -e "$revision^{commit}"
    git -C "$path" archive --format=tar --prefix="$name/" "$revision" "$@" | gzip -n > "$source/$name.tar.gz"
    printf '%s %s\n' "$name" "$(git -C "$path" rev-parse "$revision^{commit}")" >> "$source/REVISIONS.txt"
}
archive "$root" HEAD PS5-Universal-FG
archive "$root/build/lsfg-host/backend" 539b15eb988d03ecdd8a14791e70eae454975cdc LSFG-backend LICENSE third_party/lsfg-vk
archive "$root/build/lsfg-host/vma" c788c52156f3ef7bc7ab769cb03c110a53ac8fcb VulkanMemoryAllocator LICENSE.txt include
git -C "$root/build/lsfg-host/backend" show HEAD:third_party/lsfg-vk/README.md > "$app/licenses/LSFG-backend.txt"
git -C "$root/build/lsfg-host/vma" show HEAD:LICENSE.txt > "$app/licenses/VMA.txt"
archive "$upstream/PS5_Vulkan" 7f492b4c6f67a4e8c8c67a4272cfeef22abea9cc PS5_Vulkan
archive "$upstream/PS5_Mesa" 1ba9874f478657ccf6da72ce55f0260164cc0bd0 PS5_Mesa
archive "$upstream/PS5_VulkanTemplate" 91179df760df1e6c6f2d4d172bc435319d79ff3c PS5_VulkanTemplate
archive "$upstream/PS5_PayloadSDK" 611893fc25ef3e138f5bc2c90d829d8b58174cd2 PS5_PayloadSDK-title
archive "$upstream/PS5_PayloadSDK" b83202be73e930050e00de0f1b4d9ec46c0391bf PS5_PayloadSDK-radv
archive "$upstream/PS5_UpstreamSDK" 4eb701204fc3f8d31e84cf8ca272974e2be9c867 PS5_UpstreamSDK-v0.42
# Include actual zlib sources from the two builds, including Meson's wrap patch.
cache="$upstream/PS5_Vulkan/.deps/work/radv-src/subprojects/packagecache"
for file in zlib-1.3.1.tar.gz zlib_1.3.1-1_patch.zip; do
    test -s "$cache/$file"
    cp "$cache/$file" "$source/$file"
done
cp "$upstream/PS5_Vulkan/.deps/native/zlib/zlib-1.3.2.tar.gz" "$source/"
(cd "$source" && printf '%s\n' \
    '9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23  zlib-1.3.1.tar.gz' \
    'e79b98eb24a75392009cec6f99ca5cdca9881ff20bfa174e8b8926d5c7a47095  zlib_1.3.1-1_patch.zip' \
    'bb329a0a2cd0274d05519d61c667c062e06990d72e125ee2dfa8de64f0119d16  zlib-1.3.2.tar.gz' | sha256sum -c)
# Record the exact upstream SDK runtime source release and the distro builtins provenance.
printf '%s\n' 'https://github.com/llvm/llvm-project/releases/tag/llvmorg-18.1.8' \
    'https://github.com/llvm/llvm-project/releases/download/llvmorg-18.1.8/llvm-project-18.1.8.src.tar.xz' > "$source/LLVM-SOURCE.txt"
# LLVM archive is included alongside the other source inputs.
wget -q --https-only -O "$source/llvm-project-18.1.8.src.tar.xz" \
    https://github.com/llvm/llvm-project/releases/download/llvmorg-18.1.8/llvm-project-18.1.8.src.tar.xz
test "$(stat -c %s "$source/llvm-project-18.1.8.src.tar.xz")" = 132067260
tar -xOf "$source/llvm-project-18.1.8.src.tar.xz" llvm-project-18.1.8.src/llvm/LICENSE.TXT > "$app/licenses/LLVM.txt"
test -s "$app/licenses/LLVM.txt"
dpkg-query -W clang-18 libclang-rt-18-dev llvm-18-dev > "$source/HOST-LLVM-PACKAGES.txt"
clang-18 --version >> "$source/HOST-LLVM-PACKAGES.txt"
cp "$upstream/PS5_Vulkan/LICENSE" "$app/licenses/GPL-3.0.txt"
cp "$upstream/PS5_PayloadSDK/LICENSE" "$app/licenses/SDK-GPL-3.0.txt"
cp "$upstream/PS5_VulkanTemplate/LICENSE.md" "$app/licenses/Template-MIT.txt"
cp "$upstream/PS5_VulkanTemplate/ps5/third_party/volk/LICENSE.md" "$app/licenses/volk-MIT.txt"
cp "$upstream/PS5_Mesa/docs/license.rst" "$app/licenses/Mesa-license.rst"
cp -r "$upstream/PS5_Mesa/licenses" "$app/licenses/Mesa"
cp "$upstream/PS5_PayloadSDK/platform/src/regex/COPYRIGHT.musl" "$app/licenses/musl.txt"
cp "$upstream/PS5_PayloadSDK/platform/src/dlmalloc/SOURCE" "$app/licenses/dlmalloc.txt"
tar -xOf "$source/zlib-1.3.1.tar.gz" zlib-1.3.1/README > "$app/licenses/zlib-1.3.1.txt"
cp "$root/docs/NATIVE_PRIVATE_TEST.md" "$app/README.txt"
if [[ $title == PPSA99288 ]]; then
    cp "$root/docs/tests/PS5_FRAME_TRACE_025.md" "$app/FRAME_TRACE_TEST.md"
fi
if [[ $title == PPSA99300 ]]; then
    cp "$root/docs/tests/PS5_COOPERATIVE_PROCESS_042.md" "$app/PROCESS_TEST.md"
fi
cp "$app/BUILD_PROVENANCE.txt" "$source/"
cp "$app/README.txt" "$source/"
cp -r "$app/licenses" "$source/"
# No proprietary binaries or credentials are part of the UFG source archive.
(cd "$source" && sha256sum *.tar.gz *.zip *.tar.xz > SHA256SUMS && sha256sum -c SHA256SUMS)
tar -C "$scratch" -czf "$out/PS5-UFG-corresponding-source.tar.gz" source
cp "$source/REVISIONS.txt" "$app/REVISIONS.txt"
(cd "$app" && find . -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS && sha256sum -c SHA256SUMS)
# Preserve normal directory traversal and executable modes in the ZIP.
find "$app" -type d -exec chmod 0755 {} +
find "$app" -type f -exec chmod 0644 {} +
chmod 0755 "$app/eboot.bin" "$app/sce_module/libc.prx"
if [[ $title == PPSA99300 ]]; then
    chmod 0755 "$app/ufg-process-helper.self"
fi
(cd "$(dirname "$app")" && python3 -m zipfile -c "$out/$package" "$title")
python3 - "$out/$package" "$title" <<'PY'
import sys, zipfile
with zipfile.ZipFile(sys.argv[1]) as z:
    for name in (sys.argv[2]+"/eboot.bin", sys.argv[2]+"/sce_module/libc.prx"):
        assert z.getinfo(name).external_attr >> 16 & 0o777 == 0o755, name
    for entry in z.infolist():
        expected = 0o755 if entry.is_dir() or entry.filename.endswith(("/eboot.bin", ".prx", ".self")) else 0o644
        assert entry.external_attr >> 16 & 0o777 == expected, entry.filename
print("UFG_ARCHIVE_MODES_OK")
PY
python3 -m zipfile -t "$out/$package"
python3 - "$root/tools/ufg_transfer.py" "$out/ufg_transfer.py" "$out/$package" "$title" <<'PY'
import hashlib, pathlib, sys
source, target, archive, title = sys.argv[1:]
script = pathlib.Path(source).read_text()
digest = hashlib.sha256(pathlib.Path(archive).read_bytes()).hexdigest()
for key, value in (("EXPECTED_TITLE", title), ("EXPECTED_SHA256", digest)):
    anchor = key + " = None"
    assert script.count(anchor) == 1, key
    script = script.replace(anchor, key + " = " + repr(value), 1)
compile(script, target, "exec")
pathlib.Path(target).write_text(script)
PY
# Validate the actual generated standalone helper against the actual archive, offline.
python3 - "$out/ufg_transfer.py" "$title" <<'PY'
import importlib.util, sys
spec = importlib.util.spec_from_file_location("release_transfer", sys.argv[1])
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)
assert m.verified_plan(m.archive_path(None))[0] == sys.argv[2]
print("UFG_TWO_FILE_RELEASE_OK")
PY
(cd "$out" && sha256sum "$package" PS5-UFG-corresponding-source.tar.gz ufg_transfer.py > SHA256SUMS && sha256sum -c SHA256SUMS)
echo UFG_PRIVATE_TEST_BUNDLE_OK
