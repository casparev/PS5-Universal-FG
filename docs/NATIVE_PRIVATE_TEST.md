# PS5-UFG — private owner tests

For PS5-UFG Frame Trace v0.20 (PPSA99288), use [Test 025](tests/PS5_FRAME_TRACE_025.md). The coding agent transfers and verifies test builds from the shared PC over BFpilot. The owner controls manual registration and testing. The private Frame Trace ZIP includes the hardware test protocol as `FRAME_TRACE_TEST.md`.

## PS5-UFG Sequence (v0.9)

This diagnostic is for the repository owner on their own PS5 Slim 13.60 with Relapse and ShadowMountPlus. Not a public release. The application tests 120 consecutive synthetic 2560x1440 midpoint dispatches and attempts 240 alternating original/generated FIFO presents at a 59.94–60 Hz display mode. It does NOT implement LSFG, commercial-game frame capture, or demonstrate measured 60 FPS scanout. CPU verification and copies can reduce throughput. Notification and klog report submission success only. No game patch, memory reservation change, commercial-game resolution change or loader payload.

## Before use
- Download both private Actions artifacts (test application and corresponding-source materials). Verify the ZIP and source archive hashes in SHA256SUMS. Keep the application ZIP intact. Run python3 ufg_transfer.py PS5-UFG-PPSA99277.zip in a-Shell with BFpilot active. It verifies checksums, uploads to a fresh folder and sets and rereads actual PS5 file modes. Proceed only after UFG_TRANSFER_OK. Do not manually chmod all files.
- PPSA99277 is a provisional ID, not globally assigned. Check that it is not already present in ShadowMountPlus or the console's installed titles. Never overwrite another app.
- Use only the already-installed trusted homebrew manager. Close commercial games. Scan the newly transferred title in ShadowMountPlus. Keep the known-working PPSA99276 Compute title intact. Do not send eboot.bin to port 9021.
- Optional: run tools/ufg_native_log.py from the supplied source repository, on iPhone a-Shell, before manual launch. Requires an existing klog service; no service installation is part of this test.
- Launch PS5-UFG Sequence once. Expected notification: PS5-UFG: sequenza 1440p inviata OK or a failure notification. The title asks the shell to close normally after its bounded test. If it hangs or errors, stop testing; do not repeatedly launch it.
- Record visible notification, whether normal exit occurred and available logs. A success marker means all 120 compute pairs matched the oracle and 240 queue-present calls succeeded; not sustained 60 FPS or independently measured scanout. This new title is hardware unverified.

## Source and notices
The separate source archive includes pinned UFG source, PS5_Vulkan, PS5_Mesa, PS5_VulkanTemplate, both PS5_PayloadSDK snapshots, upstream SDK v0.42, the SDK's LLVM runtime source release, zlib inputs, build recipes and provenance. Source and licence notices accompany the app. The GPL-3.0-or-later dependencies include the PS5 platform layer and PS5_Vulkan runtime/build tooling. Mesa, volk, LLVM, musl and zlib have their respective licences in source and the app's notices. The combined linked program would require GPL-compatible distribution terms and corresponding source; this owner-only build does not grant a new licence to the user's entire repository or authorize public redistribution. Public release remains disabled pending owner licensing decision and source/licence review. No proprietary Lossless Scaling material included.

Rebuild using the pinned commands in .github/workflows/native-radv.yml and tools/build_native_objects.sh, check_native_link.sh, stage_native_title.sh and bundle_native_private_test.sh. Extract the snapshots into separate source directories using REVISIONS.txt to retain their provenance; the build scripts expect Git checkouts at those revisions. The upstream SDK binary is pinned and verified by its setup script; host package versions are recorded, not fully reproducible bit-for-bit.

Experimental software, no warranty. Not affiliated with Sony Interactive Entertainment or the upstream authors. No game, firmware or keys supplied.

## Historical two-file handoff (v0.12 onward)
The build generates a standalone ufg_transfer.py bound to its exact title and ZIP SHA-256. Keep PS5-UFG-<title>.zip intact next to that script in a-Shell Documents. Run python3 ufg_transfer.py without arguments, confirm SI, then scan in ShadowMountPlus after UFG_TRANSFER_OK. No extraction on iPhone, no manual chmod, no previous helper dependency. The full private GitHub artifact retains corresponding source and checksums; keep the source available separately. Hand off only the verified inner ZIP and its matching generated script for installation. The generic repository script still accepts an explicit ZIP argument. Older titles are not overwritten.
