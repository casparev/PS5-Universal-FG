# Test 027 — Readable frame marker

PS5-UFG Readable HUD v0.22 uses PPSA99290. The previous HUD alternated the words ORIGINAL and LSFG with every submitted frame at the same position. The new top-right FG ON or FG OFF label stays fixed until SQUARE changes mode. A separate two-row marker encodes the frame type and full submission ID. Each row begins with a black and white reference, then one frame-type bit and 32 ID bits. Read each number least-significant bit first, with the low word in the top row. Frame types are 0 original, 1 LSFG, and 2 synthetic.

The marker is inside the existing HUD region copied to GPU-blitted frames. The automated test decodes all three frame types and checks the stable label is unaffected. The agent collects console evidence by BFpilot.

The local WSL build from `d3ddc6c91708dbb3f459de325b05377587d0c50e` passed native linking and packaging. Python, C, Vulkan fixtures and [GitHub diagnostics](https://github.com/casparev/PS5-Universal-FG/actions/runs/48051302032) passed. The app ZIP at `build/v022-local/package` has SHA-256 `cc5c62bfc46479ba6581c2490a4624ece9b7a47556a5b82a8786a18dc0793b6a`. BFpilot verified 32 files and nine directory modes on the PS5.

The agent recovered the console log and a RESULTS image. VideoOut sampled 3,601 of 3,621 submitted flips across four segments. The two LSFG segments contributed 1,347 observed generated flips. Both originals-only segments had zero generated observations.

For the next native test, the prepared HUD replaces FG ON/OFF with a named mode and a large `FRAME INVIATI/S` value. The next line shows the separate original and generated rates. All rates are averages for the current segment and the frame marker is drawn below them. The updated overlay test covers the text, original/generated rates, and the no-sample state. Build and console verification are deferred to the next test package.
