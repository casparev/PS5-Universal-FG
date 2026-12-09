# PS5-UFG — private owner tests

The coding agent builds and verifies the exact package on the shared PC, transfers it with BFpilot to a fresh title directory, and verifies readback and file modes. The owner controls ShadowMountPlus registration, launch and interactive testing. The coding agent retrieves logs and images. For current status and known-good test evidence, see [the handoff](CODEX_HANDOFF.md).

## Historical record — PS5-UFG Sequence (v0.9)

This diagnostic is for the repository owner on their own PS5 Slim 13.60 with Relapse and ShadowMountPlus. Not a public release. The application tests 120 consecutive synthetic 2560x1440 midpoint dispatches and attempts 240 alternating original/generated FIFO presents at a 59.94–60 Hz display mode. It does NOT implement LSFG, commercial-game frame capture, or demonstrate measured 60 FPS scanout. CPU verification and copies can reduce throughput. Notification and klog report submission success only. No game patch, memory reservation change, commercial-game resolution change or loader payload.

## v0.9 protocol at release
- The release provided an app ZIP and separate corresponding sources. The transfer helper verified the ZIP checksum, used a fresh folder and verified PS5 file modes.
- PPSA99277 is a provisional ID, not globally assigned. Check that it is not already present in ShadowMountPlus or the console's installed titles. Never overwrite another app.
- Use only the already-installed trusted homebrew manager. Close commercial games. Scan the newly transferred title in ShadowMountPlus. Keep the known-working PPSA99276 Compute title intact. Do not send eboot.bin to port 9021.
- Optional: run tools/ufg_native_log.py from the supplied source repository, on iPhone a-Shell, before manual launch. Requires an existing klog service; no service installation is part of this test.
- Launch PS5-UFG Sequence once. Expected notification: PS5-UFG: sequenza 1440p inviata OK or a failure notification. The title asks the shell to close normally after its bounded test. If it hangs or errors, stop testing; do not repeatedly launch it.
- Record visible notification, whether normal exit occurred and available logs. A success marker means all 120 compute pairs matched the oracle and 240 queue-present calls succeeded; not sustained 60 FPS or independently measured scanout. This new title is hardware unverified.

## Source and notices
The separate source archive includes pinned UFG source, PS5_Vulkan, PS5_Mesa, PS5_VulkanTemplate, both PS5_PayloadSDK snapshots, upstream SDK v0.42, the SDK's LLVM runtime source release, zlib inputs, build recipes and provenance. Source and licence notices accompany the app. The GPL-3.0-or-later dependencies include the PS5 platform layer and PS5_Vulkan runtime/build tooling. Mesa, volk, LLVM, musl and zlib have their respective licences in source and the app's notices. The combined linked program would require GPL-compatible distribution terms and corresponding source; this owner-only build does not grant a new licence to the user's entire repository or authorize public redistribution. Public release remains disabled pending owner licensing decision and source/licence review. No proprietary Lossless Scaling material included.

Rebuild using the pinned commands in .github/workflows/native-radv.yml and tools/build_native_objects.sh, check_native_link.sh, stage_native_title.sh and bundle_native_private_test.sh. Extract the snapshots into separate source directories using REVISIONS.txt to retain their provenance; the build scripts expect Git checkouts at those revisions. The upstream SDK binary is pinned and verified by its setup script; host package versions are recorded, not fully reproducible bit-for-bit.

Experimental software, no warranty. Not affiliated with Sony Interactive Entertainment or the upstream authors. No game, firmware or keys supplied.

## Package provenance (v0.12 onward)
The native build generates an app ZIP, its checksums and a matching title-bound transfer helper. Keep the verified app ZIP intact on the PC, with corresponding source available separately. Earlier releases used an a-Shell handoff. Current transfers use BFpilot from the shared PC.
