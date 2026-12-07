# Native RADV final-link gate — v0.8

The owner selected 1440p for the standalone homebrew test. The previous native adapter job compiled all five objects, but did not link a GPU driver. This gate compiles RADV from its source and links the existing 1440p single-pair compute diagnostic into a native application ELF. No game code, memory reservation or graphics settings are changed.

## Reproducible inputs
- PS5_Vulkan: 7f492b4c6f67a4e8c8c67a4272cfeef22abea9cc
- PS5_Mesa: 1ba9874f478657ccf6da72ce55f0260164cc0bd0 (driver recipe's actual pin, not current HEAD)
- PS5_VulkanTemplate: 91179df760df1e6c6f2d4d172bc435319d79ff3c
- PS5_PayloadSDK for RADV: b83202be73e930050e00de0f1b4d9ec46c0391bf
- PS5_PayloadSDK for title: 611893fc25ef3e138f5bc2c90d829d8b58174cd2

Two SDK pins reproduce the upstream template's build arrangement; the final link is the first compatibility check between these exact inputs, not evidence that the hardware will accept them. Linux package versions are not fully locked, so this is not a bit-identical reproducibility guarantee.

## Build
[CI run 47798473539](https://github.com/casparev/PS5-Universal-FG/actions/runs/47798473539) runs the new workflow native-radv.yml. It builds the host Mesa CLC tools, the release RADV archive, the native title objects and the final link using the upstream radv-link.sh recipe. tools/check_native_link.sh validates archive provenance and SHA-256, records ELF metadata and checks that unresolved dynamic imports have a corresponding supported module export.

Expected UFG_NATIVE_LINK_OK means link and import gate completed. It is not a console test. This workflow publishes diagnostics only, not the ELF or an installable title. The SDK and platform layer include GPL code; retain source and licence notices and review the complete corresponding source before any linked binary is shared.

## Remaining
- Verify actual CI result, including dependency/version failures.
- Package a standalone homebrew title with a collision-free title ID, shader, runtime, complete notices/source and clean exit.
- On-device test of one 1440p midpoint pair: device identity, allocation, timing, zero mismatches, log and notification.
- Separate 60 Hz presentation/pacing test, then LSFG evaluation. No capture of commercial-game frames yet.

A successful link is not proof of GPU access, PS5 firmware compatibility, or frame generation at 60 FPS. No download/install instruction until a package is verified.

## Verified CI result

Run 47798473539, job 146558126580: completed successfully. Native objects passed, RADV release archive built at 1ba9874f4786, final ELF identified as DYN (position-independent executable), x86-64, import gate passed: `UFG_NATIVE_LINK_OK (not packaged, not hardware tested)`. Diagnostic artifact 16048993946 contains evidence only, not an executable. No PS5 execution or graphics presentation tested.
