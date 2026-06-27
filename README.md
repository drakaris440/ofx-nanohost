# OFX NanoHost v2.2

Minimal OFX launcher/host for UI and render-loop experiments.

## Build

```bash
cmake -S . -B build
cmake --build build -j
```

## Run

This version expects the full path to the actual OFX executable, not the bundle directory:

```bash
./build/ofx_nanohost \
  "/Library/OFX/Plugins/Test.ofx.bundle/Contents/MacOS/Test" \
  "ButtonParamName"
```

Optional plugin index:

```bash
./build/ofx_nanohost "/path/to/plugin/binary" "ButtonParamName" 0
```

## Changes in v2.2

- Keeps the v2.1 readability cleanup.
- Keeps `DialogSuite` intentionally unsupported / `NULL`.
- Uses a 640x480 frame instead of 1920x1080.
- Generates deterministic noisy RGBA8 frames instead of a gray frame.
- Exposes a fake clip length of `N = 10000` frames through frame range props.
- Uses frame 0 as the current frame when entering the UI.
- After the modal UI closes, runs a render loop for frames `0..9999` via `OfxImageEffectActionRender`.
- Accepts direct path to `CFBundleExecutable`, avoiding accidental `dlopen()` of sibling libraries.

## Still intentionally incomplete

- `paramGetValue` / `paramSetValue` are still stubs.
- `clipReleaseImage` intentionally leaks image objects during ABI experiments.
- No real output writing is performed.
- No clip preferences negotiation is implemented.
