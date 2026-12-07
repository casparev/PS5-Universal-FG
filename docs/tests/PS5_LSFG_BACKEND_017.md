# Test 017 — native LSFG startup diagnostic

PS5-UFG LSFG Test uses title ID PPSA99282 and version 01.000.014. The startup
test runs the same two 2560×1440 sequences as Test 016. It checks Vulkan 1.2,
FP16, extended storage formats, writes to storage images without a format and
R8 support. Vulkan objects are released before the continuous 1440p midpoint
benchmark. That benchmark keeps its synthetic generator, current controller
behavior and submission telemetry.

The startup test reads an owner-provided 3.2.2.0 DLL from
`/data/ufg-lsfg/Lossless.dll`, verifies its hash and parses shader resources
in memory. The ZIP and its matching standalone installer contain the title.
The owner's DLL is a separate runtime input.

On the READY screen, the expected line is `LSFG STARTUP TEST PASS - 4 OUTPUTS`.
`DLL UNAVAILABLE` indicates a missing file or lack of read access.
`UNSUPPORTED FEATURES` indicates that a device prerequisite is missing.
`FAIL - SEE LOG` accompanies a detailed error in the title log. The host
repeat measured 107,131,904 allocated bytes and 134,217,728 VMA block bytes
including staging. Native resource usage and shader execution await console
evidence. The continuous benchmark reports synthetic submission counts.

## Local release and transfer

The local WSL Ubuntu 24.04 build of `65fe9c2` passed the RADV link and import
checks, container integrity checks, source archive checks and standalone
installer verification. The Windows copy passed SHA-256 verification.
App ZIP SHA-256: `20955923b5152a84eab929c5c1746aeed672fcb0b243efdc896f0a7ee83fbd3f`.
Corresponding sources SHA-256: `ddad14d4f8ec795758cd533fa4abd1ce527f79442c0819bb8a80430863330596`.
The app ZIP, generated installer and separate source archive are in
`build/v014-local/package` on the owner's PC. WSL keeps the pinned RADV
build in `~/ufg-build/PS5_Vulkan`. Staging and ZIP creation ran on the Linux
filesystem to preserve executable and directory modes.

BFpilot verified all 32 title files by readback and all nine directory modes
under `/data/homebrew/PPSA99282`. The owner authorized a separate PC-to-console
transfer of their Steam DLL. Its checksum matched the expected input on the
console. The independent GitHub build is
[47916267524](https://github.com/casparev/PS5-Universal-FG/actions/runs/47916267524).

## Owner hardware result

The owner's photograph of the v0.14 LIVE screen shows
`LSFG STARTUP TEST PASS - 4 OUTPUTS`. The real backend generated and validated
four 2560×1440 outputs across two sequences, with a history reset between them.
The same screen shows PASS for all five diagnostic shader fixtures.

The LIVE benchmark uses the synthetic midpoint generator and labels that mode
`LSFG OFF`. It showed 946 original and 946 synthetic submissions at 60.00
total submissions/s, zero pixel errors and 0.244 ms mean GPU dispatch time.
The selected mode was 59.940 Hz. Scanout and HDMI were N/A. Continuous LSFG
timing and presentation, and the controller stop/restart check, remain open.
