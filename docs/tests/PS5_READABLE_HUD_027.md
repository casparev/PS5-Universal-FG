# Test 027 — Readable frame marker

PS5-UFG Readable HUD v0.22 uses PPSA99290. The previous HUD alternated the words ORIGINAL and LSFG with every submitted frame at the same position. The new top-right FG ON or FG OFF label stays fixed until SQUARE changes mode. A separate two-row marker encodes the frame type and full submission ID. Each row begins with a black and white reference, then one frame-type bit and 32 ID bits. Read each number least-significant bit first, with the low word in the top row. Frame types are 0 original, 1 LSFG, and 2 synthetic.

The marker is inside the existing HUD region copied to GPU-blitted frames. The automated test decodes all three frame types and checks the stable label is unaffected. The agent collects console evidence by BFpilot.
