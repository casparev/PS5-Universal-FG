# PS5-UFG Compute — private owner test (v0.8)

This diagnostic is for the repository owner on their own PS5 Slim 13.60 with Relapse and ShadowMountPlus. Not a public release. The application tests one synthetic 2560x1440 midpoint compute dispatch. It does NOT implement LSFG, commercial-game frame capture, or display 60 generated frames/s. The screen may be blank while it runs; a notification and klog are the intended outputs. No game patch, memory reservation change, commercial-game resolution change or loader payload.

## Before use
- Download both private Actions artifacts (test application and corresponding-source materials). Verify the ZIP and source archive hashes in SHA256SUMS. Extract locally; verify the app's SHA256SUMS.
- PPSA99276 is a provisional ID, not globally assigned. Check that it is not already present in ShadowMountPlus or the console's installed titles. Never overwrite another app.
- Use only the already-installed trusted homebrew manager. Close commercial games. Install the separate title folder by the same method used for the FSR4 showcase. Do not send eboot.bin to port 9021.
- Optional: run tools/ufg_native_log.py from the supplied source repository, on iPhone a-Shell, before manual launch. Requires an existing klog service; no service installation is part of this test.
- Launch PS5-UFG Compute once. Expected notification: PS5-UFG: test compute 1440p OK or a failure notification. The title asks the shell to close normally after its bounded test. If it hangs or errors, stop testing; do not repeatedly launch it.
- Record visible notification, whether normal exit occurred and available logs. A success marker means one compute pair passed; not sustained FPS or display output. Hardware compatibility is unverified.

## Source and notices
The separate source archive includes pinned UFG source, PS5_Vulkan, PS5_Mesa, PS5_VulkanTemplate, both PS5_PayloadSDK snapshots, upstream SDK v0.42, the SDK's LLVM runtime source release, zlib inputs, build recipes and provenance. Source and licence notices accompany the app. The GPL-3.0-or-later dependencies include the PS5 platform layer and PS5_Vulkan runtime/build tooling. Mesa, volk, LLVM, musl and zlib have their respective licences in source and the app's notices. The combined linked program would require GPL-compatible distribution terms and corresponding source; this owner-only build does not grant a new licence to the user's entire repository or authorize public redistribution. Public release remains disabled pending owner licensing decision and source/licence review. No proprietary Lossless Scaling material included.

Rebuild using the pinned commands in .github/workflows/native-radv.yml and tools/build_native_objects.sh, check_native_link.sh, stage_native_title.sh and bundle_native_private_test.sh. Extract the snapshots into separate source directories using REVISIONS.txt to retain their provenance; the build scripts expect Git checkouts at those revisions. The upstream SDK binary is pinned and verified by its setup script; host package versions are recorded, not fully reproducible bit-for-bit.

Experimental software, no warranty. Not affiliated with Sony Interactive Entertainment or the upstream authors. No game, firmware or keys supplied.
