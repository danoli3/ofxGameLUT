# OpenGL ES / WebGL example

Animated lit geometry, colour chart, neutral ramp and an original/graded split.
No media or GUI dependencies. UI is drawn after grading. Built-in looks expect
**display-referred sRGB code values** in ordinary non-sRGB textures. Prepare
HDR/log/wide-gamut sources before this pass; it does no tone mapping.

Tap the look name to cycle presets; drag the image to move the divider.
Keyboard: **[ / ]** or arrows for presets, **+ / -** for strength.
Resize/rotate to resize the scene FBO. iOS requests Retina rendering.

## Build and run

Install Emscripten and the matching openFrameworks Emscripten libraries first.
From the addon root (each build replaces the same output):

```sh
emmake make -C example_opengles GLES_VERSION=3 -j4 Release # WebGL2, default
emmake make -C example_opengles GLES_VERSION=2 -j4 Release # WebGL1
python3 tests/serve_web.py
```

Open http://localhost:8060/example_opengles/index.html . The server supplies
COOP/COEP headers for threaded oF builds. Use the supplied Makefile/config.make:
the ES2 define must reach oF's core as well as the addon. Switching versions can
rebuild the shared oF core cache.

The tested oF window initially assumes ES3 even when its first request creates
WebGL1. This example requests version 2 but caps the ES2 build at WebGL1, entering
oF's fallback branch where it correctly selects renderer ES2. The config also
disables the platform's ES3/backwards-compatibility linker flags for that build.
The addon uses a small native WebGL draw bridge to isolate its private VAO from
Emscripten's client-array emulation; oF scene drawing keeps its standard behaviour.
This is an example configuration workaround; no oF source is patched. A WebGL2
build requires WebGL2 and does not promise automatic fallback.

For iOS, open `example_opengles.xcodeproj`, choose your signing team and device,
then Run. Set **GAME_LUT_GLES_VERSION=2** in build settings for ES2; default is 3.
`main_ios.mm` selects the renderer; `main.cpp` is the web/desktop entry point.

```sh
xcodebuild -project example_opengles/example_opengles.xcodeproj \
  -target example_opengles -configuration Release -sdk iphoneos \
  CODE_SIGNING_ALLOWED=NO GAME_LUT_GLES_VERSION=3 build
```

The project includes addon sources and the standard oF iOS core build phase.
Use `OFX_GAME_LUT_SKIP_CORE_BUILD=YES` only with a matching prebuilt core.
Simulator builds need simulator core and third-party archives too.
See [actual validation evidence](../VALIDATION.md).

## Backends and precision

Auto uses 3D RGB16F on ES3/WebGL2, a tiled 2D atlas on ES2/WebGL1. Blue slices form
a roughly square grid: red runs horizontally, green vertically. Bilinear sampling
within texel-centre bounds and mixing adjacent blue slices implements trilinear
interpolation without slice bleed. 33³ uses 198×198 texels; 65³ uses 585×520.
Domains, alpha and texture orientation follow the main API contract.

ES2 requires **OES_vertex_array_object** and fragment **highp**. Floating storage
requires **OES_texture_half_float + OES_texture_half_float_linear**, or
**OES_texture_float + OES_texture_float_linear**. Missing capabilities report an
error. ES inputs use normalized 2D textures; desktop rectangle sources continue
to work. Global ARB texture settings are never changed.

The library requires floating storage by default. This display example explicitly
sets `Settings::allow8BitFallback=true`: if neither filterable floating format is
available it uses RGBA8 and shows **8-bit**. That fallback rejects values outside
[0,1]. Half-float rounds to binary16 and rejects values beyond ±65504. CPU data
retains float32. Query `getBackend()`, `getStorageFormat()` and `isQuantized()`.
The 8-bit fallback is a quality tradeoff.

## GPU validation

```sh
./tests/run_cpu.sh
python3 tests/compile_targets.py ios --gles 2 --example
python3 tests/compile_targets.py ios --gles 3 --example
python3 tests/compile_targets.py emscripten --gles 2 --example
python3 tests/compile_targets.py emscripten --gles 3 --example
emmake make -C example_opengles GLES_VERSION=2 VALIDATE=1 -j4 Release
```

`VALIDATE=1` runs CPU/GPU comparisons before the scene starts, requiring floating
storage. Tests cover Auto/Atlas2D, identity and an asymmetric diagnostic LUT,
domains, 0/.4/1 strength, both alpha modes, flips, 17³/33³/65³, all presets, GL state,
feedback, resize, capture and independent instances. RGB tolerance **2/255**;
alpha must match exactly. Readback exists only in the opt-in validator.
Results appear in the console and `#lut-validation`. In Xcode add
`OFX_GAME_LUT_VALIDATE=1` to preprocessor definitions.

For automation, run an isolated Chrome with a temporary profile,
`--headless --remote-debugging-port=9237`, serve the example, then run
`node tests/browser_test.mjs` (Node 22+). Do not attach to a personal browser.
The desktop `make` build exercises the atlas on GL3.2+, not an ES context.
