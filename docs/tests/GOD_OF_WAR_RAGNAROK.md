# God of War Ragnarök — primary commercial-game LSFG candidate

Status: planned, unverified. Target PS5 Slim 13.60 Relapse (owner reported). Replaces Cyberpunk 2077 as first commercial-game candidate; controlled homebrew validation remains a prerequisite.

## Configuration
- Native PS5 edition; installed title ID PPSA08330 and application version 6.006.00 as reported by owner. Build fingerprint and runtime compatibility remain unverified.
- Favor Quality (official 2160p / 30 FPS target on base PS5).
- HFR, VRR and HDR off for initial 60 Hz SDR test. Display capability reported: up to 4K120.
- LSFG 2x, target 30 real plus 30 generated frames per second, with no game patches, memory reservation modifications or forced changes to internal resolution.
- Only consider HFR 40 FPS or 120 Hz output after the initial test passes. X4 is experimental and backend capability unverified.

## Validation gates
1. Confirm toolchain smoke-test runtime on target hardware independently of the game.
2. Validate capture, synchronization, presentation and resource budget in a controlled homebrew renderer; no access to the commercial game until a suitable authorized integration path is established.
3. Evaluate legitimately obtained LSFG assets in the test renderer. Do not bundle proprietary assets.
4. Confirm the reported title ID and exact game version at runtime, record baseline frame pacing, GPU cost, latency and artifacts. Keep automatic activation disabled.
5. Reject configurations that require game patches or exceed available resources.

## Proposed game test scenes
- Static menu and HUD, subtitles and inventory.
- Slow and rapid camera movement, foliage and fine geometry.
- Combat, particles, occlusion and character silhouette.
- Transitions, pause/resume and game exit.
- Compare stock Quality output and experimental FG output; count unique presented frames, not just HDMI refresh rate.

## Can an independent PS5 application acquire this game's original frames?

**Open for PPSA08330 6.006.00 on the owner's Slim 13.60.** LSFG needs successive completed color images before UFG's own output is composed. A GPU-readable copy with a documented lifetime would suffice. The game can have already drawn its own HUD. The consumer does not need the game's internal render targets or ownership of its original allocation. A missing overlay in a saved clip is consistent with layer selection at multiple points in the pipeline.

| Evidence reviewed | Consequence for this title |
| --- | --- |
| Santa Monica Studio's console 06.06 note documents Power Saver compatibility. Its media instructions describe exporting gallery files. Its feature announcement for frame generation concerns the PC edition. | These sources identify no PS5 interface through which an independent local client can acquire a live image. The public notes do not inventory private partner APIs. [Console 06.06](https://support.sms.playstation.com/hc/en-us/articles/42678578786829-Patch-Notes-v-06-06) · [Media instructions](https://support.sms.playstation.com/hc/en-us/articles/10414270077837-Gathering-Media) · [PC edition](https://blog.playstation.com/2024/08/08/god-of-war-ragnarok-pc-system-requirements-revealed/) |
| In UFG's public SDK pin, the caller supplies the buffer descriptions to `sceVideoOutRegisterBuffers2`. Flip status reports which presentation argument was shown. Neither publishes another title's pixels. The two v0.34 console runs also failed to preserve the ordinary probe across a title switch. | Any proposed provider must identify both the source of the pixels and the supported consumer context while the game retains focus. [VideoOut declarations](https://github.com/mihawk-99/PS5_PayloadSDK/blob/611893fc25ef3e138f5bc2c90d829d8b58174cd2/platform/include/ps5platform/videoout.h) · [Lifecycle evidence](PS5_CAPTURE_CLIENT_LIFECYCLE.md#owner-confirmed-switch) |
| Other commercial PS5 games already do frame generation inside their renderer. EA shipped it in Immortals of Aveum. The community's game-specific ps5-mvfg implementation was already reviewed by UFG. Its maintainer also lists Slim 13.60 reports and describes reducing the game's GPU memory allocation on base consoles. | Console capability and an independent external interface are separate claims. Neither example documents a provider for the shipping Ragnarök executable. [EA release notes](https://www.ea.com/games/immortals-of-aveum/immortals-of-aveum/news/update-1064) · [Previous UFG review](../LSFG_RESEARCH.md#findings-from-upstream-documentation) |

### A game-renderer reference with identifiable source pixels

The PS5 Quake3e port at `45dea6a44049c53a28fbbff09c81b2aae9d3968d` pins engine `2b375bd1e29a86cefce5d5ff1f67909ff9cfa497`. When video capture is requested, `RB_SwapBuffers` calls `RB_TakeVideoFrameCmd` between `vk_end_frame` and `vk_present_frame`. The video capture command calls `vk_read_pixels`, which waits for the rendering fence and selects the dedicated capture image, the renderer color image, or the current swapchain image, depending on renderer configuration. It then copies or blits to a host-visible image. This identifies a real producer and synchronization point from source. The capture branch is conditional and allocates a readback image. Its sustained cadence on the owner's console is unmeasured. [Pinned PS5 port](https://github.com/griches/PS5_Quake3e/tree/45dea6a44049c53a28fbbff09c81b2aae9d3968d) · [Frame order](https://github.com/ec-/Quake3e/blob/2b375bd1e29a86cefce5d5ff1f67909ff9cfa497/code/renderervk/tr_backend.c#L1705-L1767) · [Video readback](https://github.com/ec-/Quake3e/blob/2b375bd1e29a86cefce5d5ff1f67909ff9cfa497/code/renderervk/tr_init.c#L1138-L1166) · [Image selection and rendering fence](https://github.com/ec-/Quake3e/blob/2b375bd1e29a86cefce5d5ff1f67909ff9cfa497/code/renderervk/vk.c#L7686-L7723)

Use this as a reference for identifying a game's own final image if a candidate reader appears. An integration into this open renderer would establish coverage only for a cooperating title. The existing UFG marker producer is already sufficient for the first controlled experiment.

### Avcap2 and VideoOutSecondary follow-up

The public AnyPS5 snapshot records both VideoOutSecondary entries as unresolved functions that throw on invocation. Its Avcap2 declarations likewise leave capture-related signatures and behavior unverified. In contrast, the inspected PBS call path has a concrete output contract: it returns encoded H.264. The archive dependency between the modules therefore leaves two implementation inputs open: an authorized operation to acquire and release an uncompressed image, and a consumer context that stays scheduled beside the foreground game. Another copy of the same libraries would leave these questions open. The next console test is the two-frame control below, conditional on identifying that operation and context. [AnyPS5 VideoOutSecondary](https://github.com/boykopovar/AnyPS5/blob/1fe2e1e05dc80f8eb4c616ec5e6945a1bcf3f958/docs/dev/debt/libSceVideoOutSecondary.md) · [AnyPS5 Avcap2](https://github.com/boykopovar/AnyPS5/blob/1fe2e1e05dc80f8eb4c616ec5e6945a1bcf3f958/docs/dev/debt/libSceAvcap2.md) · [PBS source review](PS5_AVCAP2_SEPARATION_034B_036A.md#source-findings-pinned-read-only)

WSL `readelf -dW` checked the declared dependencies of all 13 owner-supplied modules available locally. Both recording variants depend on Avcap2, while only the native variant directly declares Avcap2mvr. Avcap2mvr directly declares the encoder and resource arbitrator. VideoOutSecondary declares both VideoOut and Avcap2. The streaming engine declares video decoders and network libraries, consistent with playback. The graphics drivers declare VideoOut, while Composite declares a system graphics driver. This narrows the source review to the acquisition and recording boundary. The dependencies give no direction of pixel flow or proof that an external client can acquire and release a frame. The selected files contain no copy of CompositeExt and the review did not require a further console download. No console call or native test was performed.

### Expanded library inventory

The local `LIBS_FROM_PS5` directory contains 45 distinct ELF64 little-endian modules. Their file sizes, SHA-256 digests and complete declared ELF dependencies are recorded in the local build evidence. Thirteen match the earlier ZIP byte for byte. The other 32 extend the review chiefly into sharing, playback, decoding and media resource management.

| Candidate | Finding |
| --- | --- |
| GameLiveStreaming, Share and SharePlay | GameLiveStreaming and SharePlay declare an IPC dependency. Share also declares VideoOut. The observed public capabilities concern broadcast control, sharing or screenshots. Stream8 publishes encoded H.264. No reviewed source documents a continuous local raw-image acquisition operation. [GameLiveStreaming notes](https://github.com/boykopovar/AnyPS5/blob/a8f75df229ef524b922c92a6f3f9194062ae7ab3/docs/dev/debt/libSceGameLiveStreaming.md) · [SharePlay notes](https://github.com/boykopovar/AnyPS5/blob/a8f75df229ef524b922c92a6f3f9194062ae7ab3/docs/dev/debt/libSceSharePlay.md) · [Stream8](https://github.com/lescanotomas/ps5-stream8) |
| VideoCoreInterface, VideoCoreServerInterface and VideoNativeExtEssential | VideoNativeExtEssential declares dependencies on the decoder, audio decoders and the VideoCore server interface. The public server-interface notes describe playback, streams, subtitles and thumbnails. They provide no live foreground-title pixel contract. [VideoCore server notes](https://github.com/boykopovar/AnyPS5/blob/a8f75df229ef524b922c92a6f3f9194062ae7ab3/docs/dev/debt/libSceVideoCoreServerInterface.md) |
| Decoder and player libraries | AvPlayer and the streaming engines connect to decoder libraries. Several native decoders also depend on graphics and VideoOut, consistent with rendering an image supplied by a decoder. That still requires input media. [Native decoder precedent](https://github.com/MisterTemaki/MediaPlayerClassicPS5#hardware-decoding-hdr-and-surround) |
| ImageUtil and remaining modules | ImageUtil declares JPEG and JPEG XR dependencies. Graphics drivers and display settings are already accounted for. The update, input, speech and ancillary modules yielded no additional raw-image candidate from the dependencies. |

The expanded collection adds no verified consumer for the raw original frames. The acquisition candidate remains the VideoOutSecondary and Avcap2 boundary. This review covered ELF metadata and public sources. It produced no new console measurement.

### Raw two-frame control on the PC

The existing marker tool accepts two ordered, full-screen, linear 2560×1440 BGRA snapshots plus the producer's completed originals-only log. It accepts a declared byte stride for padded rows. A pass requires two readable original markers with consecutive increasing IDs inside the same source session. Duplicate, reversed, skipped or generated IDs fail. Truncated and oversized snapshots are rejected.

```sh
python -m tools.ufg_capture_marker --raw-pair first.bgra second.bgra --source-log producer.log --session 1
```

The pair check validates supplied pixels. Source identity, timing, image lifetime and foreground coexistence still require evidence from the provider and the PS5. Host controls use synthetic images at the native marker geometry.

### Two-day decision plan

1. **Day one, identify the provider.** The public source and title review above is complete. The remaining platform question belongs with PlayStation Partners' Tools and Middleware program. Prepared question for the technical channel: “On a retail PS5, can a local middleware client acquire successive uncompressed color images of a separate, unmodified foreground title with the user's consent, before system overlays and video encoding? If supported, which execution context remains scheduled while the title retains input, which SDK interface supplies the image, and how does the client wait for completion and release it? Is this available on retail firmware 13.60 or restricted to development hardware?” A sample or public contract identifying those operations would also resolve the documentation dependency. The inquiry is drafted and unsent. Partner onboarding and response times are external dependencies. [PlayStation Partners](https://partners.playstation.net/) · [SIE developer support and documentation](https://sonyinteractive.com/en/news/blog/showing-your-game-to-playstation/)
2. **Day two, test a qualifying interface if available.** Keep LSFG off. First, leave the existing marked UFG producer in the foreground and make the independent client running on the same PS5 acquire and release two successive distinct full images. Verify their pixel markers against the producer log, and record dimensions, format, monotonic read times and completion status. Then run a moving segment of at least 20 seconds with a 30-originals/s target. Record repeats, gaps and order. The existing proposed thresholds are at least 29 distinct original advances/s and at least 95% readable marker frames. A bounded evidence window leaves the interactive session under the owner's control. Test a known visible output-only marker and the same marker deliberately present in a positive-control input. Record the synchronized independent display observation. Missing or unmatched display evidence leaves layer separation open. The stage in the rendering pipeline also needs source or provider documentation. [Existing controls and thresholds](PS5_CAPTURE_PATH_COMPARISON_036C.md) · [Two-region comparison](PS5_PROGRAMMABLE_SURFACE_044.md#consolidated-decision)
3. **Decide on Ragnarök.** If the same provider explicitly supports unmodified retail titles and the control passes, use that reader unchanged with Ragnarök in an ordinary moving gameplay scene. Record the provider's source-title identity, output geometry and timestamps, several consecutive local pixel samples and a change of scene visible in contemporaneous independent evidence. The title must keep focus and respond throughout. A sequence of changing hashes alone cannot identify the producer or prove its cadence. Keep presentation and LSFG as subsequent milestones. If the interface is devkit-only, requires title integration or lacks a verifiable acquisition contract within the window, record that specific dependency and keep the commercial hardware test blocked. A firmware snapshot cannot supply a running lease on an image or demonstrate concurrent access.

This increment is a source review and test plan. Five existing PC marker-comparison tests passed. No new PS5 frames were acquired.

## Sources
- https://www.playstation.com/en-us/games/god-of-war-ragnarok/
- https://www.pushsquare.com/news/2022/11/official-god-of-war-ragnarok-ps5-ps4-graphics-modes-revealed
