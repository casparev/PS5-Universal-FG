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
