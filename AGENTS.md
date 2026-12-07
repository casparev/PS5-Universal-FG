# PS5-Universal-FG — instructions for coding agents

Read docs/CODEX_HANDOFF.md first, then docs/ARCHITECTURE.md, docs/TELEMETRY.md, docs/NATIVE_PRIVATE_TEST.md, relevant test reports and the actual source. The owner communicates in Italian and works from iPhone (a-Shell) and their own PS5; do not assume PC access.

## Non-negotiable scope
- Target an owner-controlled native homebrew application first. LSFG is the preferred generator, then other image-only approaches. Commercial-game frame access and coexistence are unresolved; do not claim universal support based on a standalone app.
- No FPS patches/unlocks, graphics settings or resolution overrides in games, memory reservation/budget changes, modified commercial game executables, automatic installation or launch. Never touch other titles or delete/overwrite existing owner installations. Keep unsupported configurations disabled.
- Use only legitimately obtained user-supplied Lossless.dll 3.2.2.0 subject to applicable license terms. Do not execute it, commit or distribute it or its extracted proprietary shaders. Review upstream license and include corresponding source and notices for GPL-linked native builds. No credentials in source.
- Keep the 1440p native test scene continuously moving during active tests; no fixed frame/time limit. CROSS starts a fresh measurement, CIRCLE stops and freezes results, CROSS restarts, manual close through PS menu. Preserve controller behavior, overlay and user control in every future graphical test.
- SQUARE toggles frame generation during a live session while the scene and video continue. Preserve the same original-frame cadence target, reset LSFG history on re-enable and log each mode as its own measurement segment. Keep the toggle in future native test builds.
- Distinguish original/generated submissions, actual display-confirmed flips (only if verified), mode refresh, HDMI, GPU timings, resource allocations, oracle errors and LSFG status. Never call submission FPS scanout FPS. If unsupported or unmeasured, N/A. Keep warmup/results out of measured session. Known-motion synthetic reference is not LSFG.
- Deliver only two files for installation: intact app ZIP and standalone version-bound Python installer runnable without arguments from a-Shell Documents. Keep full corresponding sources available separately. Verify local and remote checksums, normalize executable/directory modes, never chmod other titles, never require manual extraction or permission changes. Stop on failure. Keep the known-good prior app and unique Title IDs.

## Development and evidence
- Preserve working releases; use separate development branches while another native build runs. Verify branch heads, actual workflow conclusion and artifact digest; do not present queued builds as finished.
- Use existing pinned SDK, Mesa/RADV and build scripts. Keep exact source revisions and integrity checks; never bypass failed checksums or hide required imports. Cache only verified matching driver artifacts and generated dispatch tables if implemented.
- Host gate: python3 -m unittest discover -s tests -v; cmake -S . -B build -DUFG_VULKAN_PROBE=ON -DCMAKE_BUILD_TYPE=Debug; cmake --build build --parallel; ctest --test-dir build --output-on-failure. Run actual shader-validation fixtures where available. Host CPU Vulkan is not PS5 hardware evidence.
- Native adapter and full RADV workflows are separate gates. Do not claim hardware success until the owner supplies evidence. Document measured results, failures, open questions, exact version, and commit/run identifiers in docs/tests/.
- No access to owner's console LAN from cloud by assumption. Owner performs installation and hardware tests. Provide clear Italian instructions and two-file handoff, not invented download links.
- Read existing files before editing, reconcile concurrent changes without force pushes, maintain source provenance and keep claims tied to actual observations. Report blockers and incomplete work explicitly.
