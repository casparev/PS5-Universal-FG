# Test 033 — Live transfer of PC clip frames

v0.28 PPSA99296 opens an authenticated TCP receiver only while the title uses CLIP PC. The PC sender transmits at most one unacknowledged numbered RGBA frame at a time. The receiver checks the token, sequence, phase and pixel bytes against the trusted preloaded fixture, and verifies that the accepted frame can satisfy an actual input request. DUSK and NIGHT use local inputs.

The sender targets 30 frames/s. The receiver makes bounded nonblocking reads in each input step, keeping a single cached version of each clip phase. When no matching phase has arrived, the title uses the existing preloaded image. Each closed CLIP PC segment logs received and rejected packets, fresh first uses, cached uses and fallback inputs. With LSFG active those input counters refer to its newly acquired source image for each pair. With originals only they refer to the displayed original input. Frame submissions and VideoOut cadence remain separate.

For the first test use TRIANGLE twice from DUSK in LIVE. The agent runs the sender from the PC while CLIP PC is active. Validate acknowledgements, fresh input use, fallbacks and VideoOut, then repeat with SQUARE. This is a cooperative transfer control for a known fixture. Arbitrary frame ingestion, remote game capture and independent PS5 presentation remain open.
