# PS5 resource test 002 (v0.4)

Standalone `UniversalResourceProbe.elf`, built with the pinned SDK via the Diagnostic builds workflow. This is a prerequisite test, not a Vulkan GPU benchmark.

Test with all games closed and manual execution only, after the successful owner-reported smoke test 001. The probe queries the direct-memory address-space size (not free memory), attempts one 1 MiB allocation of ordinary direct memory (type 0, 16 KiB alignment), and releases it immediately. No mappings, GPU submissions, driver initialization, game process access, persistent settings, or game memory reservation changes. Stop on errors; do not loop or autoload.

Expected completion marker: `UFG_RESOURCE_OK` after allocation and release both return zero. Record the entire log; any failure, missing marker, or timeout is inconclusive or a failed prerequisite, not evidence that LSFG is impossible. The address-space size is not the amount of available VRAM. A small successful allocation does not establish sufficient memory for frame generation, nor does it establish GPU access.

API declarations checked against [ps5-mvfg v0.9 driver header](https://github.com/Swordpdf/ps5-mvfg/blob/v0.9/driver/ps5vk_private.h) and SDK v0.50 exports; no upstream driver implementation bundled.

The upstream Vulkan driver requires a platform-specific graphics module toolchain and dependencies. It has not been linked or tested on this PS5. Actual GPU submission, Vulkan, capture, presentation and LSFG remain separate validation gates. God of War Ragnarök PPSA08330 6.006.00 remains the primary unverified game target.

Build: [resource probe CI](https://github.com/casparev/PS5-Universal-FG/actions/runs/47787126277). Console result: FAIL (owner-reported).

## Owner-provided result

```text
Checksum OK
PAYLOAD INVIATA
UFG_RESOURCE_BEGIN v0.4
direct_address_space_bytes=0
UFG_RESOURCE_FAIL invalid_direct_capacity
```

The payload ran and returned logs. Capacity query returned zero, so allocation was never attempted. Cause unknown; the result does not imply exhausted VRAM. Do not retry allocation by bypassing the capacity check. The next development build adds best-effort native success/failure notifications; their return codes are independent of test status. No graphics access or LSFG verified.
