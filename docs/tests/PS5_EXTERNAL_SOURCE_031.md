# Test 031 — External startup image

v0.26 PPSA99294 uses a fixture generated on the PC and transferred separately by BFpilot. The title reads only its versioned source file at startup. It checks size and format, computes its SHA-256, copies an image derived from it into the LSFG input, reads the copy back and checks all pixels. Four LSFG startup outputs must beat their repeat baselines. READY shows the last startup output and saves an app-buffer image. Startup and file transfer are outside the continuous timing window.

The PC compares the source SHA-256 with the title log and checks the READY image. The continuous DUSK/NIGHT run still tests the owned local scene. This control uses a file and a GPU copy, with BFpilot as the separate transport process.

The pinned PS5 Mesa winsys disables external file descriptors. The Vulkan external host memory extension is an import path. The current VideoOut WSI exposes one opaque plane. These interfaces leave zero-copy sharing between two PS5 titles and simultaneous independent presentation unresolved.
