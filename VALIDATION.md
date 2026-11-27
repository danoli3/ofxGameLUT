# First milestone validation

Initially validated on 26 November 2026, with the ES2/ES3 follow-up on 27 November,
in the head repository `danoli3/ofxGameLUT`,
starting at `6c95f04` (initial MIT licence only; no existing implementation).
The licence is unchanged. These validation runs preceded publication of the
implementation; later commits are recorded in Git history.

## Environment and architecture

Local openFrameworks commit `9aaf66cfd3da16dd91424df9147117845bce56e1`,
`git describe`: `0.12.2-RC1-1-g9aaf66cfd` (the source version macros still say
0.12.1). Apple Clang 21.0.0, arm64 macOS SDK 27.2; iPhoneOS SDK 27.2 targeting
arm64 iOS 15.0; Emscripten 7.0.0-git.

- `src/ofxGameLUTData.{h,cpp}`: GL-independent, bounded transactional parser,
  validated RGB data, trilinear CPU reference, original presets and export.
- `src/ofxGameLUT.{h,cpp}`: owned RGB16F `GL_TEXTURE_3D`, desktop rectangle/2D
  shader variants, ES 300 2D variant, direct GPU pass and optional capture.
  Raw GL drawing preserves oF's shader cache. Pixel replacement preserves alpha;
  premultiplied grading is explicit. GL state guards include separate read/draw
  framebuffer bindings and raw viewport. Capture reuses its state storage.
- `example-basic`, `example-multiView`: generated scenes, media-free examples.
- `example-gpuValidation`: reference pixel comparisons and state regressions.
- `tests/run_cpu.sh`, `tests/test_data.cpp`, `tests/compile_targets.py`: CPU tests
  and real SDK translation-unit compilation. `tools/export_presets.cpp`: CPU exporter.
- `addon_config.mk`, `.gitignore`, `README.md`, `THIRD_PARTY_NOTICES.md` and this
  file: metadata, usage, contracts, provenance and validation evidence.

The original parser/GPU implementation and first six looks were independently
written. The expanded Social library adapts 24 MIT-licensed Instagram.css colour
recipes. See THIRD_PARTY_NOTICES.md and licenses/instagram.css-MIT.txt for source
commit, adapted files and the full upstream notice.

## Commands and results

Run from the addon root unless a command changes directory. All macOS builds used
the standard local oF makefiles and existing core/libraries. Those makefiles write
shared object caches under the surrounding oF checkout; no oF source was changed.
The pre-existing modified projectGenerator/apothecary submodules were untouched.

```sh
./tests/run_cpu.sh
```

**Passed**, C++17 with `-Wall -Wextra -Werror -pedantic` and AddressSanitizer /
UndefinedBehaviorSanitizer. Covers exact identity grid values at 2³, 17³, 33³,
65³; ordering and domain mapping/clamping; comments, quoted titles and whitespace;
malformed/truncated/extra/nonfinite data; 1D/combined files; integer overflow;
configured memory/file/line limits; failed-load preservation; deterministic preset
generation and exact binary32 export/reparse round trips.

```sh
c++ -std=c++17 -Wall -Wextra -Werror -Isrc \
  src/ofxGameLUTData.cpp tools/export_presets.cpp -o /tmp/ofxGameLUT-export-presets
mkdir -p /tmp/ofxGameLUT-presets
/tmp/ofxGameLUT-export-presets /tmp/ofxGameLUT-presets
```

**Passed**: all six 33³ presets exported, with no GL context.

```sh
make -C example-basic -j4 Release > /tmp/ofxGameLUT-macos-build.log 2>&1
make -C example-multiView -j4 Release > /tmp/ofxGameLUT-multi-build.log 2>&1
make -C example-gpuValidation -j4 Release > /tmp/ofxGameLUT-gpu-build.log 2>&1

OFX_GAME_LUT_SMOKE=1 example-basic/bin/example-basic.app/Contents/MacOS/example-basic \
  > /tmp/ofxGameLUT-basic-run.log 2>&1
OFX_GAME_LUT_SMOKE=1 example-multiView/bin/example-multiView.app/Contents/MacOS/example-multiView \
  > /tmp/ofxGameLUT-multi-run.log 2>&1
example-gpuValidation/bin/example-gpuValidation.app/Contents/MacOS/example-gpuValidation \
  > /tmp/ofxGameLUT-gpu-run.log 2>&1
```

**Passed**: all three examples build/link. Basic and multiView each rendered six
frames and exited successfully in smoke mode. The context requested GL 3.2 core;
the macOS driver supplied **GL 4.1 Metal - 90.5**, GLSL 4.10. The addon shaders use
`#version 150`; this is not an exact GL 3.2 driver runtime test.

GPU validation **passed 48 CPU/GPU reference cases**: identity and an asymmetric
channel-swizzled diagnostic LUT with unequal input domains; GL_TEXTURE_2D and
GL_TEXTURE_RECTANGLE; both orientation flags; strengths 0, .4, 1; straight and
premultiplied alpha including zero alpha. Max absolute RGB error was
**0.00200003**, within **2/255 ≈ 0.00784314**. Alpha matched exactly in RGBA8.
Additional checks passed for 17³ and 65³ GPU identity, FBO-to-FBO orientation,
failed LUT upload preservation, RGB16F range rejection, direct/process feedback
rejection, independent instances, output resize, capture resize/draw, custom shader
program/VAO, active unit, samplers, enable flags, colour mask, pixel unpack buffer
and layout (including desktop byte swapping), separate read FBO and raw viewport.
Capture allocation also preserves arbitrary active-unit texture/renderbuffer/PBO
bindings and clear colour.
Expected error logs from negative tests are followed by the PASS line.
Readback is confined to this validator, not the core addon. Smoke runs are not a
manual visual evaluation of every preset or a performance benchmark.

```sh
python3 tests/compile_targets.py ios
python3 tests/compile_targets.py emscripten
```

**Passed, compile-only**: both addon `.cpp` files become real arm64 iOS objects
using native `<OpenGLES/ES3/gl.h>`, and wasm32 Emscripten objects using GLES3
headers. Commands and diagnostics are recorded in
`/tmp/ofxGameLUT-ios-compile.log` and `/tmp/ofxGameLUT-emscripten-compile.log`.
The script prints the temporary object directory. iOS compilation reports Apple's
OpenGLES deprecation warnings; some oF headers report unused parameters.
No iOS application was linked, signed or run. No claim of iOS GPU/shader runtime
validation is made. The examples' desktop entry points need an iOS project/app
lifecycle, as described in README.md.

```sh
emmake make -C example-basic -j4 Release > /tmp/ofxGameLUT-web-build.log 2>&1
```

**Blocked at link** after successful oF/addon/application compilation. This local
oF installation has no Emscripten FreeType, libtess2 or FreeImage library directories.
`wasm-ld` reports unresolved `FT_Get_Char_Index`, `FT_Get_Kerning`, `tessNewTess`,
`tessTesselate` and `FreeImage_DeInitialise` (among other tess functions) in the
core oF object. No unrelated oF dependency repair was attempted. The browser app
cannot run until these dependencies are supplied; WebGL runtime is untested.

Build output was captured verbosely in `/tmp`; the last 200 lines were inspected
first, followed by narrow searches for compiler/link errors. These logs are
local temporary evidence, not checked-in build artifacts.

```sh
em++ -std=c++17 -O1 -sENVIRONMENT=node -sEXIT_RUNTIME=1 -sALLOW_MEMORY_GROWTH=1 \
  -Isrc src/ofxGameLUTData.cpp tests/test_data.cpp -o /tmp/ofxGameLUT-cpu.js
node /tmp/ofxGameLUT-cpu.js
```

**Passed** the CPU suite as wasm32 in Node 22.23.2 with Emscripten's default
exception-catching-disabled configuration. Size parsing uses checked decimal
accumulation and does not depend on exceptions to reject oversized input. Logs:
`/tmp/ofxGameLUT-wasm-cpu-build.log`, `/tmp/ofxGameLUT-wasm-cpu-run.log`.

## Compatibility matrix (updated 27 November 2026)

| Target | Addon + new example compilation | Example link | Runtime evidence |
|---|---|---|---|
| macOS programmable GL3.2+ / GLSL150 | Pass | Pass | GL4.1 Metal: Texture3D and Atlas2D, each 48 diagnostic cases plus 30 presets; portable example smoke passes |
| iOS ES2 / GLSL ES100 | Pass, real arm64 SDK headers | Pass, unsigned arm64 device app with prebuilt oF core | Device runtime untested; simulator blocked by local core/dependency archive symbols |
| iOS ES3 / GLSL ES300 | Pass, real arm64 SDK headers | Pass, unsigned arm64 device app with prebuilt oF core | Device runtime untested; same simulator blocker |
| WebGL1 / GLSL ES100 | Pass, Emscripten wasm32 | Pass, complete application | Headless Chromium/SwiftShader: floating atlas, 108 CPU/GPU cases, exact alpha; interleaved oF draws and visual split checked |
| WebGL2 / GLSL ES300 | Pass, Emscripten wasm32 | Pass, complete application | Headless Chromium/SwiftShader: 108 cases with 3D + atlas, exact alpha; interleaved oF draws and visual split checked |
| Fixed renderer / ES1 | Parser independent | Unsupported | Clear setup rejection; no live old-context test |

## Limits and next milestone

ES2 needs OES vertex arrays, fragment highp and filterable half/float extensions.
The optional RGBA8 fallback is explicit and rejects out-of-range LUT entries; that
fallback and the ES2 float32 extension path have not had browser runtime coverage
here (the browser selected half-float). Half-float rounds binary32 entries and
rejects overflow. No tetrahedral interpolation, 1D shapers, colour-space inference,
tone mapping, spatial effects, automatic context-loss recovery or benchmarks.
CPU resource limits and actual 3D/atlas texture dimensions are checked.

Next: run both renderer versions on physical iOS devices and Safari/mobile WebGL,
repair/rebuild the local simulator dependency archives, and add reproducible CI
coverage. Headless SwiftShader validates correctness, not mobile performance.

## 30-look catalogue follow-up

Added 24 non-spatial Social recipes from Instagram.css commit
`b08f80f0578926e24ad195a26bdc0fc7f46749da`, keeping the original six preset enum
values and transforms. `getPresets()` exposes metadata and suggested strengths;
`setPreset()` preserves strength. Identity remains the default. No Adobe default
profile files are redistributed. The private Matrix still/example remain ignored.

The following commands passed with the expanded library:

```sh
./tests/run_cpu.sh
c++ -std=c++17 -Wall -Wextra -Werror -Isrc src/ofxGameLUTData.cpp tools/export_presets.cpp -o /tmp/ofxGameLUT-export-presets
mkdir -p /tmp/ofxGameLUT-presets-30
/tmp/ofxGameLUT-export-presets /tmp/ofxGameLUT-presets-30
make -C example-basic -j4 Release
make -C example-multiView -j4 Release
make -C example-gpuValidation -j4 Release
python3 tests/compile_targets.py ios
python3 tests/compile_targets.py emscripten
em++ -std=c++17 -O1 -sENVIRONMENT=node -sEXIT_RUNTIME=1 -sALLOW_MEMORY_GROWTH=1 -Isrc src/ofxGameLUTData.cpp tests/test_data.cpp -o /tmp/ofxGameLUT-catalog-cpu.js
node /tmp/ofxGameLUT-catalog-cpu.js
example-gpuValidation/bin/example-gpuValidation.app/Contents/MacOS/example-gpuValidation
```

CPU tests additionally verify 30 unique deterministic LUTs, finite bounded grid
values, catalogue IDs/names, suggested strengths, invalid-preset preservation,
all 30 float32 export/reparse round trips, and independently calculated Inkwell
black/white/red values. The exporter generated 30 cubes plus `presets.tsv`.
Each cube carries the original and upstream MIT notices as comments. A separate
local integration check loaded all exported files with the actual parser,
compared every value to regeneration and confirmed both copyright notices.

GPU validation passed the original 48 cases plus all 30 catalogue looks over a
multi-colour alpha-varying source, with unchanged strength and exact alpha.
Maximum RGB error including the catalogue was **0.00252908**, below 2/255.
`example-basic` and the private Retina Matrix example passed six-frame smoke runs.
No claim of pixel-identical CSS browser or official Instagram filter matching is
made; tests compare GPU output with the sampled CPU LUT, not Instagram's app.

Verbose build logs are `/tmp/ofxGameLUT-catalog-{basic,multi,gpu,matrix}-build.log`;
runtime logs are `/tmp/ofxGameLUT-catalog-{gpu,basic,matrix}-run.log`.
The new wasm CPU logs are `/tmp/ofxGameLUT-catalog-wasm-{build,run}.log`.
SDK compilation continues to use `/tmp/ofxGameLUT-{ios,emscripten}-compile.log`.
iOS runtime and WebGL browser runtime remain untested; the previously recorded
full web application dependency/link blocker remains unresolved.

## ofxImGui private example follow-up

On 27 November 2026 the ignored `example_matrix` UI was switched to the installed
ofxImGui addon (local commit `67a6a17`, Dear ImGui 1.93.0). It provides a searchable
30-look catalogue, category filters, strength/divider sliders, suggested strength,
view/neutral-preview controls and `.cube` file selection. Mouse/keyboard capture
is respected. Core `src/` and `addon_config.mk` have no ImGui dependency.

`make -C example_matrix -j4 Release` passed after correcting the local oF
file-dialog accessor call. Six-frame runtime/screenshot validation passed with
ImGui 1.93.0, a 2840x1880 framebuffer and 2x Retina scale. Build and runtime logs:
`/tmp/ofxGameLUT-imgui-matrix-build.log`, `/tmp/ofxGameLUT-imgui-matrix-run.log`.
The final panel was visually checked and the app reopened. No third-party GUI
source was copied into this repository; ofxImGui remains an external example-only
dependency. The private still and all Matrix example files remain Git-ignored.

On 27 November the example overlays were simplified: basic retains only the look
name/strength, multiView retains the two look names, and the private Matrix view
uses a compact ImGui panel with no explanatory header/footer. Instructions,
colour contracts, source credits and licence notices remain in documentation.
All three examples rebuilt and passed six-frame smoke runs. The cleaned Matrix
layout was visually checked at 2x Retina and reopened. Logs:
`/tmp/ofxGameLUT-clean-{basic,multi,matrix}-{build,run}.log`.

## ES2/ES3 and portable-example follow-up

Additional local oF snapshot: `8472bd648c907da8fcd82060e16722b4c6cf50ce`.
No surrounding oF implementation source was edited. The new iOS project uses the
MIT oF template metadata; see THIRD_PARTY_NOTICES and licenses/openFrameworks-MIT.txt.
Parser, atlas packing, shaders, IEEE half conversion and native WebGL bridge are
independent implementations. Root LICENSE remains unchanged.

Changes: `src/ofxGameLUTAtlas.h` packs a roughly square blue-slice atlas and converts
ES2 half-float uploads; `src/ofxGameLUTShaders.h` generates GLSL150/ES100/ES300
variants. Auto retains sampler3D on modern contexts and selects sampler2D on ES2.
GL state guards select only APIs available in the actual context. ES2 capture
attaches portable depth16 at the colour texture's physical dimensions, avoiding
the local oF forced combined depth/stencil path. CPU tests verify atlas red/green/
blue ordering and half-float boundary/tie cases.

Emscripten client-array emulation can rewrite private VAOs immediately before
`glDrawArrays`. The addon configures/draws only its own quad using native WebGL
through `GL.currentContext.GLctx` (Emscripten 7.0.0), leaving the emulated client
attributes untouched. The validation harness interleaves actual oF rectangle
draws, preventing a shader-only test from hiding this integration bug. Normal
scene drawing and the original/graded split were also visually inspected.

Exact CPU and SDK-object commands (all passed):

```sh
./tests/run_cpu.sh
python3 tests/compile_targets.py ios --gles 2 --example
python3 tests/compile_targets.py ios --gles 3 --example
python3 tests/compile_targets.py emscripten --gles 2 --example
python3 tests/compile_targets.py emscripten --gles 3 --example
```

Each SDK check compiles the addon, ofApp and matching platform entry point. These
are not runtime checks. Logs: `/tmp/ofxGameLUT-{ios,emscripten}-es{2,3}-compile.log`;
CPU log: `/tmp/ofxGameLUT-gles-cpu.log`.

Exact device build/link commands (both passed, no signing):

```sh
xcodebuild -project example_opengles/example_opengles.xcodeproj \
  -target example_opengles -configuration Release -sdk iphoneos \
  CODE_SIGNING_ALLOWED=NO GAME_LUT_GLES_VERSION=3 OFX_GAME_LUT_SKIP_CORE_BUILD=YES build
xcodebuild -project example_opengles/example_opengles.xcodeproj \
  -target example_opengles -configuration Release -sdk iphoneos \
  CODE_SIGNING_ALLOWED=NO GAME_LUT_GLES_VERSION=2 OFX_GAME_LUT_SKIP_CORE_BUILD=YES build
```

Logs: `/tmp/ofxGameLUT-ios{2,3}-build.log`. Used the installed arm64 oF core,
iPhoneOS SDK27.2, deployment iOS15. Device runtime was not available. Simulator
attempt (compilation passed; link failed) used:

```sh
xcodebuild -project example_opengles/example_opengles.xcodeproj \
  -target example_opengles -configuration Debug -sdk iphonesimulator \
  CODE_SIGNING_ALLOWED=NO GAME_LUT_GLES_VERSION=3 OFX_GAME_LUT_SKIP_CORE_BUILD=YES \
  LIB_OF_DEBUG=../../../libs/openFrameworksCompiled/lib/ios/iphonesimulator/openFrameworksiOSDebug.a \
  GCC_PREPROCESSOR_DEFINITIONS='$(inherited) OFX_GAME_LUT_ES_VERSION=3 OFX_GAME_LUT_VALIDATE=1' build
```

`/tmp/ofxGameLUT-ios3-sim-build.log`: undefined arm64 symbols `FT_Get_Char_Index`,
`FT_Get_Kerning` and tess2 functions in the installed simulator archive. No
simulator runtime pass is claimed; no dependency archives were patched.

The installed oF web libraries were incomplete. Downloaded the official
[Apothecary v12.2.0 emscripten_32 archive](https://github.com/openframeworks/apothecary/releases/download/v12.2.0/openFrameworksLibs_v12.2.0_emscripten_32.tar.bz2)
to `/tmp/ofxGameLUT-emscripten-libs.tar.bz2`, extracted it to
`/tmp/ofxGameLUT-web-libs`, and constructed `/tmp/ofxGameLUT-web-of` with these
libraries, local oF source/templates and copies of this addon/ofxEmscripten.
This isolates dependency downloads from the host installation and public repo.
Actual full build commands:

```sh
emmake make -C example_opengles GLES_VERSION=2 VALIDATE=1 OF_ROOT=/tmp/ofxGameLUT-web-of -j4 Release
emmake make -C example_opengles GLES_VERSION=3 VALIDATE=1 OF_ROOT=/tmp/ofxGameLUT-web-of -j4 Release
python3 tests/serve_web.py
```

Build logs: `/tmp/ofxGameLUT-web{1,2}-build.log`. Last 200 lines inspected first,
then narrow searches for compiler/linker errors. Standard installations with
complete web libraries omit the OF_ROOT override. The ES2 example exports the
force-ES2 define to the recursive core build as well as the application.

Browser test command (separate temporary Chrome profile, no user browsing data):

```sh
'/Applications/Google Chrome.app/Contents/MacOS/Google Chrome' \
  --headless --no-first-run --no-default-browser-check \
  --user-data-dir=/tmp/ofxGameLUT-chrome-cdp --remote-debugging-port=9237 \
  --remote-allow-origins=http://localhost:9237 --use-angle=swiftshader \
  --enable-unsafe-swiftshader about:blank
node tests/browser_test.mjs http://localhost:8060/example_opengles/index.html 9237 /tmp/ofxGameLUT-web1-preview.png
# Rebuild with GLES_VERSION=3, then use /tmp/ofxGameLUT-web2-preview.png.
```

Runtime logs: `/tmp/ofxGameLUT-web{1,2}-runtime.log`. Expected error messages are
intentional invalid-data/feedback tests. Each run compares 108 cases across Auto
and forced atlas, 30 presets, 17/33/65 identities, domain/alpha/flip/strength
combinations, state, feedback, resize, capture and independent instances. Alpha
must match exactly; RGB tolerance is 2/255. The browser script also resizes the
canvas to 960×600. Readback exists only in opt-in validation.

Desktop commands (passed):

```sh
make -C example-gpuValidation -j4 Release
example-gpuValidation/bin/example-gpuValidation.app/Contents/MacOS/example-gpuValidation
make -C example_opengles -j4 Release
OFX_GAME_LUT_SMOKE=1 example_opengles/bin/example_opengles.app/Contents/MacOS/example_opengles
```

Both desktop backends passed 48 diagnostic cases plus all 30 catalogue looks:
max RGB errors 0.00252908 (3D) and 0.00245893 (atlas); alpha exact. Smoke pass.
Logs: `/tmp/ofxGameLUT-atlas-gpu-{build,run}.log` and
`/tmp/ofxGameLUT-gles-desktop-{build,run}.log`. The desktop example requests GL3.2;
this is not evidence of native ES runtime support.

Final browser result on Chrome 158.0.8127.38, ANGLE/Vulkan SwiftShader (LLVM10):
WebGL1 and WebGL2 each passed 108 cases, maximum RGB error **0.0020724**, below
2/255 (0.00784314), with exact alpha. Browser resize to 960×600 passed. Both
original/graded scene screenshots were inspected. WebGL1 used filterable half-float
atlas; WebGL2 Auto used RGB16F sampler3D and also tested a forced RGBA16F atlas.
The saved WebGL1 build was served from `/tmp/ofxGameLUT-web1-validated` on port8062
for its final resize check while WebGL2 occupied the main build output.

Final sampler precision follow-up: ES100 and ES300 explicitly declare highp
sampler2D (in addition to highp float and the ES300 highp sampler3D). The final
ES100 vertex/fragment sources were exported with a C++ program including
`ofxGameLUTShaders.h` and compiled/linked in a real WebGL1 context; passed
(`/tmp/ofxGameLUT-es100-shader-link.log`). The full WebGL1 108-case runtime above
preceded this sampler-precision declaration; WebGL2 was rebuilt and rerun after it.
No physical mobile GPU precision claims are made.

A final clean WebGL2 build (VALIDATE omitted) also passed a browser startup smoke
and screenshot check: no abort message or validation overlay, both scene halves
visible. Command: `emmake make -C example_opengles GLES_VERSION=3 OF_ROOT=/tmp/ofxGameLUT-web-of -j4 Release`.
Logs: `/tmp/ofxGameLUT-web2-demo-{build,runtime}.log`; screenshot:
`/tmp/ofxGameLUT-opengles-clean-preview.png`. The local preview server remains at
http://localhost:8060/example_opengles/index.html while this session is running.

## Original underwater collection (40 presets total)

Added ten original display-referred sRGB recipes: UnderwaterBlue, Green,
DeepOcean, Tropical, Lagoon, Kelp, Arctic, Abyss, Reef and NightDive (each enum
has the Underwater prefix). Existing IDs 0–29 retain their values. Catalogue
category, descriptions and suggested strengths are available through getPresets;
setPreset still preserves caller strength. The private ofxImGui example adds an
Underwater filter and keeps Film/Social categories separate. It remains ignored.
The original MIT licence is unchanged; these recipes use no third-party LUTs.

`waterRecipes` / `applyWater` specify continuous luminance-based saturation,
contrast, brightness/channel gains, shadow/highlight tint and selective warm-colour
retention. README documents the equations and their creative/non-corrective role.
Only one selected LUT is uploaded; generation and export remain GL-independent.

Validation commands and results:

- `./tests/run_cpu.sh`: passed under ASan/UBSan, including all 40 unique finite
  bounded deterministic presets and exact export/reparse round trips. New checks
  cover stable enum IDs, blue/green/kelp colour direction, progressively darker
  DeepOcean/Abyss midtones, brighter Tropical and warm Reef subject retention.
- `make -C example-gpuValidation -j4 Release`, then the built executable: passed
  on desktop GL4.1. Each backend ran 48 reference cases plus all 40 catalogue
  looks; RGB max error 0.00252908 (3D) / 0.00245893 (atlas), alpha exact.
- `make -C example_matrix -j4 Release`, then `OFX_GAME_LUT_SMOKE=1` running the
  app executable: passed, six frames, 2× Retina, ofxImGui 1.93.1. No private media
  or code was added to the public distribution.
- `emmake make -C example_opengles GLES_VERSION=3 VALIDATE=1 OF_ROOT=/tmp/ofxGameLUT-web-of -j4 Release`,
  then `node tests/browser_test.mjs`: passed 128 WebGL2 GPU cases (40 presets
  across 3D/atlas plus diagnostic cases), RGB max error 0.0020724 at tolerance
  2/255, exact alpha; browser resize 960×600 passed.
- `python3 tests/compile_targets.py TARGET --gles VERSION --example`: all four
  combinations ios/emscripten × 2/3 passed. This collection change does not add
  new iOS or WebGL1 runtime evidence beyond the preceding platform validation.
- `c++ -std=c++17 -Wall -Wextra -Werror -Isrc src/ofxGameLUTData.cpp tools/export_presets.cpp -o /tmp/ofxGameLUT-export-presets`,
  then `/tmp/ofxGameLUT-export-presets /tmp/ofxGameLUT-underwater-presets Underwater`:
  passed, ten 33³ cubes, 11-line TSV manifest, original MIT notice in each file.
  Social attribution is included only on Social exports. Unknown category names
  fail before opening the manifest.

Logs: `/tmp/ofxGameLUT-underwater-cpu.log`,
`/tmp/ofxGameLUT-underwater-{gpu,matrix}-{build,run}.log`,
`/tmp/ofxGameLUT-underwater-web-{build,runtime}.log`, and
`/tmp/ofxGameLUT-underwater-{ios,emscripten}-es{2,3}.log`.
The normal WebGL2 demo was rebuilt without VALIDATE after these checks.

## Public AI lobby mockup example

Added `example-matrix` for public posting, separate from the ignored private
`example_matrix` study. Built-in image_gen generated `bin/data/lobby-neutral.png`
from text alone; its exact prompt and actual 1672×941 dimensions are recorded in
`example-matrix/ARTWORK.md`. No film still or other image reference was supplied.
The artwork is neutral display-referred sRGB input, compared directly against
SimulationGreen at .85 strength. The public example uses the source texture
without staging FBOs or approximate neutralisation. Source/graded/split modes,
40-look category/search UI and .001 strength control use ofxImGui after grading.

Commands (passed):

```sh
make -C example-matrix -j4 Release
OFX_GAME_LUT_SMOKE=1 OFX_GAME_LUT_SNAPSHOT=1 \
  example-matrix/bin/example-matrix.app/Contents/MacOS/example-matrix
```

Logs: `/tmp/ofxGameLUT-matrix-public-{build,run}.log`. GL4.1 Metal, ofxImGui1.93.1,
6 frames; 2840×1880 framebuffer with uiScale2. Verified the macOS bundle's
NSHighResolutionCapable is a boolean true. Visually checked the screenshot,
including the same correctly oriented source on each side and ungraded controls.
The captured image is included at `example-matrix/preview.png`. Its only scene
media is the project's AI artwork. Normal operation has no screenshot readback.
