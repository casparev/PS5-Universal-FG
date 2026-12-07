# Proposed architecture

1. Host-side profile registry: exact model, firmware, environment and validated backend revision.
2. Diagnostic backend: determine whether a documented or authorized homebrew graphics interface can expose frames and presentation timing. No memory writes in the initial diagnostic.
3. Capture interface: timestamps, frame dimensions, color format, GPU synchronization and resource ownership.
4. Interpolation core: evaluate optical flow on prerecorded or synthetic footage on a PC before integrating hardware.
5. Presentation and pacing: deliver real and generated frames in order, accounting for refresh rate, GPU budget and latency.
6. Launcher: enable only for configurations that passed hardware tests. Unknown configurations remain disabled.

## Milestones

- M0: repository, profile format and PC-only compatibility checker.
- M1: establish toolchain and a minimal homebrew diagnostic on the target environment.
- M2: prove frame capture and presentation in a controlled homebrew application.
- M3: measure 2x interpolation, latency, frame pacing and artifacts.
- M4: validate additional authorized test applications; investigate commercial-game applicability separately.
- M5: optional automatic launcher with explicit enable/disable and recovery behavior.

## Open risks

- Universal graphics access and presentation are unproven.
- Firmware 13.60 and Relapse compatibility require separate validation.
- GPU scheduling, HDR, UI ghosting and display refresh constraints.
- PS4 backward compatibility may need an entirely different backend.
- No automatic patching or installation is implemented.
