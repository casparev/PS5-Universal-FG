# Architecture and feasibility gates

## Independent Capture and Present

The standalone UFG homebrew is the reference for owned image capture, LSFG X2 and VideoOut observation. Current research addresses an independent producer that continues rendering while UFG acquires images and presents a timed sequence.

1. Establish an authorized image source with a defined producer, ownership, format, color, stride, timestamps, lifetime and synchronization. A raw surface before encoding may still include composition. A compressed stream can qualify capture behavior and original IDs when it carries a verifiable source marker.
2. Verify a separate presentation surface with the producer still moving. Compare the actual UFG test pattern on the display and in the captured source before enabling dynamic updates. PBS includes PrefBar, while the owner reported that native recording excludes it. The exact UFG surface remains untested. [Separation evidence](tests/PS5_AVCAP2_SEPARATION_034B_036A.md) · [Stream8 readiness](tests/PS5_CAPTURE_PATH_COMPARISON_036C.md)
3. Measure GPU coexistence and independent original-only passthrough before LSFG. Keep buffers bounded and preserve frame identity and order. The independent presenter needs the next original before it can emit the interpolated frame. Verify `O0 → G01 → O1 → G12 → O2`, added latency and safe return to native output.

The independent route stays blocked until both interfaces are identified and tested. A source may be qualified separately using advancing originals from an owned foreground title. A presentation surface may be qualified separately using numbered images while the foreground title retains input and keeps rendering. Once both are available, test the actual source and surface together with a distinct output marker and a positive capture control. Only a passing overlap test advances to timed original-only passthrough. [Source status](tests/PS5_CAPTURE_PATH_COMPARISON_036C.md) · [Surface status](tests/PS5_PROGRAMMABLE_SURFACE_044.md)

The milestones below describe the earlier standalone work and its original goals.

## Original prototype plan

1. Host-side profile registry: exact model, firmware, environment and validated backend revision.
2. Diagnostic backend: determine whether a documented or authorized homebrew graphics interface can expose frames and presentation timing. No memory writes in the initial diagnostic.
3. Capture interface: timestamps, frame dimensions, color format, GPU synchronization and resource ownership.
4. Interpolation core: evaluate optical flow on prerecorded or synthetic footage on a PC before integrating hardware.
5. Presentation and pacing: deliver real and generated frames in order, accounting for refresh rate, GPU budget and latency.
6. Launcher: enable only for configurations that passed hardware tests. Unknown configurations remain disabled.

## Scope and generator order

- No game patches, FPS unlocks, resolution overrides or graphics quality changes.
- First backend: LSFG, using a legitimately obtained user copy subject to applicable license terms.
- Later: MihawkGen and an image-only optical-flow backend. Motion-vector interpolation is optional research, not a requirement for universal compatibility.
- Separate capture, generator and presentation interfaces. No generator may change game simulation or native frame rate settings.
- Initial test: controlled homebrew at stock 30 FPS, 60 Hz SDR, 2x interpolation. Record real and generated FPS independently, GPU cost, dropped frames, pacing, latency and artifacts. If timing or resource requirements are not met, fall back to native output.
- Never bundle proprietary Lossless Scaling binaries, extracted shader packs or assets.

## First commercial-game candidate

God of War Ragnarök (Favor Quality, 2160p/30 FPS target) precedes Cyberpunk 2077. Controlled homebrew capture and presentation validation remains mandatory before testing a commercial title. See [test plan](tests/GOD_OF_WAR_RAGNAROK.md).

## Milestones

- M0: repository, profile format and PC-only compatibility checker.
- M1: establish toolchain and a minimal homebrew diagnostic on the target environment.
- M2: prove frame capture and presentation in a controlled homebrew application.
- M3: evaluate LSFG integration and measure 2x interpolation, latency, frame pacing and artifacts.
- M4: validate additional authorized test applications; investigate commercial-game applicability separately.
- M5: optional automatic launcher with explicit enable/disable and recovery behavior.

## Open risks

- Universal graphics access and presentation are unproven.
- Firmware 13.60 and Relapse compatibility require separate validation.
- GPU scheduling, HDR, UI ghosting and display refresh constraints.
- PS4 backward compatibility may need an entirely different backend.
- Game patching is explicitly out of scope. No automatic installation is implemented yet.

## Native graphics direction (v0.6)

The owner's native FSR4 showcase rendered at 2560x1440 and reported 60 FPS; ELF-context direct memory returned zero. Native application and control payload are separate components. The controlled prototype targets 1440p (not a commercial-game resolution override). See [midpoint reference](tests/PS5_MIDPOINT_005.md). The first compute shader uses known synthetic motion and validates the exact output on host Vulkan. This is a pipeline diagnostic only, not a new FG backend or LSFG. Native RADV build, app installation and display integration remain outstanding. Keep all existing game constraints.
