# ofxGameLUT

Lightweight GPU colour grading for the openFrameworks programmable renderer.
One source texture, one GPU pass, no runtime addon dependencies or CPU readback.
MIT, copyright © 2026 Dan Rosser. See [LICENSE](LICENSE).

Targets desktop OpenGL 3.2 core (GLSL 150), iOS OpenGL ES 2/3 and Emscripten
WebGL 1/2 (GLSL ES 100/300). ES3/WebGL2 use a 3D texture; ES2/WebGL1 use a tiled
2D atlas. ES2 requires fragment highp, OES vertex arrays and filterable float or
half-float textures, unless the caller explicitly enables the 8-bit fallback.
The fixed renderer is unsupported. See [example_opengles](example_opengles/README.md)
for the portable example and [VALIDATION.md](VALIDATION.md) for actual evidence.

The Emscripten pass configures/draws its private VAO through a small native WebGL
bridge, preserving oF's client-array emulation state as well as GL state. It uses
the current Emscripten context, verified with Emscripten 7.0.0.

## Install and run

Place this repository at `openFrameworks/addons/ofxGameLUT`. Add `ofxGameLUT` to
`addons.make`, or select it in the oF project generator. The examples contain
standard `src`, `addons.make`, `Makefile` and `config.make` files; regenerate IDE
projects with your installed project generator. The core and generated-geometry
examples need no media downloads or GUI addons. The optional `example-matrix`
bundles original AI artwork and uses `ofxImGui`. On macOS:

```sh
make -C example-basic -j4 Release
(cd example-basic/bin && ./example-basic.app/Contents/MacOS/example-basic)
make -C example-multiView -j4 Release
```

`example-basic`: animated lit geometry, saturated colours, neutral ramp and chart.
Keys **[ / ]** browse all presets (**1–6** retain the original shortcuts),
**+/-** adjust strength, **space** toggles original/graded
split. Resizing reallocates the scene FBO only when necessary. UI is drawn last.
`example-multiView` renders the scene once and grades it with two independent
instances: directly to the window on the left, into an externally owned FBO on
the right. Its one final FBO presentation is intentional; the core `process`
operation has no staging copy.

[`example-matrix`](example-matrix/README.md): public Matrix-inspired grading
mockup, using an original AI-generated neutral sci-fi lobby illustration and a
clean ofxImGui panel. Drag the original/graded divider, search all 40 looks and
adjust strength to .001 precision. Requires the sibling `ofxImGui` addon; Retina
enabled. The artwork and exact generation prompt are included. The private
film-still study remains excluded from Git.

![AI-generated lobby grading example with ofxImGui controls](example-matrix/preview.png)

For WebGL or iOS use `example_opengles`, which includes a selectable ES2/ES3
entry point and an iOS Xcode project. An oF installation with libraries for the
selected target is necessary. The other example entry points target desktop.

```cpp
// In an iOS .mm entry point; ofApp should derive from ofxiOSApp.
#include "ofxiOS.h"
// include your ofApp.h
// ofiOSWindowSettings settings;
// settings.glesVersion = OFXIOS_RENDERER_ES3;
// settings.enableDepth = true;
// ofCreateWindow(settings);
// return ofRunApp(new ofApp);
```

## API

```cpp
#include "ofxGameLUT.h"
ofxGameLUT grade; // one independent instance per view/grade

// setup(), on the render thread after creating a programmable GL context:
if (!grade.setup()) ofLogError() << grade.getLastError();
grade.setPreset(ofxGameLUT::Preset::SimulationGreen);
grade.setStrength(0.8f);

// draw(), after rendering your scene into sceneFbo:
grade.draw(sceneFbo.getTexture(), 0, 0, ofGetWidth(), ofGetHeight());
// draw UI afterwards
```

All operations that can fail return `bool` and set `getLastError()`. Check their
results. A successful operation clears the error. Loading/parsing/uploading is
transactional: errors retain the previous working LUT. `setup()` installs Identity;
it is idempotent until `clear()`. `setPreset()` and `setLUT()` require setup first.
The class owns GL resources, is noncopyable and must be cleared/destroyed on the
render thread **before** destroying its context. After context loss, clear and
setup again. Context loss/recreation is not automatic.

```cpp
if (!grade.loadCube("looks/custom.cube")) ofLogError() << grade.getLastError();
// oF data-relative path, or an absolute path

// Caller allocates destination once, and again only on size change:
ofFboSettings s;
s.width = 1280; s.height = 720;
s.textureTarget = GL_TEXTURE_2D; // explicit: never alter global ARB settings
s.internalformat = GL_RGBA8; s.numSamples = 0;
ofFbo destination; destination.allocate(s);
grade.process(sourceTexture, destination);

// Optional scene-capture convenience:
if (grade.begin(ofGetWidth(), ofGetHeight())) {
    // drawScene();
    grade.end();
    grade.draw(0, 0, ofGetWidth(), ofGetHeight());
}
```

`begin(w,h)` allocates a non-MSAA RGBA8/depth FBO only on first use or size change,
clears it transparent, then starts capture. Pair only successful begins; nesting
on the same instance is rejected. `end()` ends capture without drawing. Use
`getCapture()` for inspection or external presentation. Use an external floating
FBO and a separate tone-map pass for HDR pipelines.

`draw(texture,x,y,w,h)` grades directly into the current render target using the
oF model/view/projection matrices. Coordinates are corner anchored regardless
of oF rect mode/texture anchor. Width and height must be finite and positive.
`process(texture,fbo)` fits the source to the full destination, with independent
horizontal/vertical scaling; it does not allocate the destination. Destination
must be allocated, non-MSAA and have one colour attachment. Resolve MSAA source
FBOs via `getTexture()` first. `GL_TEXTURE_2D` and desktop `GL_TEXTURE_RECTANGLE`
sources are supported. Other targets, invalid inputs and feedback loops (including
a source attached to the active draw FBO) are rejected. The caller must provide a
complete, finite-valued source texture; normal oF texture filtering applies.

The source's `tex_t`/`tex_u` extent and `bFlipTexture` are honoured relative to the
oF render surface orientation. Set `bFlipTexture` correctly for externally
created textures. No forced vertical flip or global ARB setting changes occur.

Rendering **replaces** pixels in the destination rectangle. The addon disables
blend, depth, cull, scissor, stencil and rasterizer discard for its pass and
restores them, colour write masks, program, VAO/buffer, texture/sampler bindings
and active unit. `process` also uses oF's FBO view/style stacks to restore the
framebuffer, viewport and matrices. A raw GL pass avoids disturbing oF's custom
shader cache. Desktop framebuffer sRGB encoding is disabled during the pass and
restored. Source/destination texture contents are the only intended changes.
For compositing, first `process` to your own FBO and then draw that with your
chosen alpha blend mode. The direct operation deliberately does not blend alpha.

Strength clamps to `[0,1]` (nonfinite → 0). Strength zero returns the sampled
source exactly in the shader, before domain clamping or alpha conversion; target
format precision and source resampling still apply. Source alpha is always
preserved. Default `AlphaMode::Straight` grades RGB directly. For premultiplied
input call `setAlphaMode(ofxGameLUT::AlphaMode::Premultiplied)`; it unpremultiplies,
grades/mixes, then premultiplies again. At alpha zero it produces zero RGB when
strength is nonzero; at strength zero it preserves even hidden source RGB.
Premultiplied display RGB is not interchangeable with linear-light premultiplication.

## Colour contract

All built-in looks consume and emit **display-referred sRGB RGB code values**, with
no implicit transfer-function or gamut conversion. Identity is exact at CPU LUT
grid points. The LUT is creative grading, **not a tone mapper**. For a linear HDR
scene, expose/tone-map separately, convert to sRGB primaries and encode the sRGB
transfer function before grading. For log camera footage, apply the proper
manufacturer/log-to-display transform first. Convert wide-gamut sources to the
chosen working display gamut first. A `.cube` filename does not identify its
input colour space; imported LUTs require a caller-known contract.

Store these code values in ordinary `GL_RGBA8`, `GL_RGBA16F` etc., **not**
`GL_SRGB8_ALPHA8` textures, which auto-decode on sampling. Known sRGB source and
`process` destination formats are rejected. On ES, use a non-sRGB FBO when calling
`draw` into an FBO as well. Do not add another sRGB encode after this pass. The
addon cannot discover an external image/video decoder's colour management or a
custom default framebuffer's colour configuration; configure those explicitly.
Grain, bloom, halation, vignette and lens distortion are spatial/temporal effects
and belong in other passes.

## CPU data and .cube support

`ofxGameLUTCPU::Data` includes only the C++ standard library. `parse(stream,error)`
and `loadCube(path,error)` work without GL; CPU paths are literal filesystem paths,
unlike the addon's oF-relative loader. Upload separately with `grade.setLUT(data)`.
`sample(rgb)` provides a trilinear reference for **validated** data and finite input.
Data fields are public for custom LUT creation; validate before sampling.

The strict Adobe-style reader supports a quoted `TITLE`, `LUT_3D_SIZE`, optional
`DOMAIN_MIN/MAX`, comments (including trailing comments), whitespace, scientific
notation and exactly N³ finite RGB triples in **red-fastest** order:
`index = r + N*g + N*N*b`. Metadata must precede data. Defaults are domain `[0,1]`.
Input is normalized by the declared domain and clamped at its edges; output LUT
values may exceed `[0,1]`. Unknown directives, duplicate metadata, partial triples,
extra/truncated entries, nonfinite values and invalid domains are rejected with
line information. 1D/combined shaper LUTs and `*_INPUT_RANGE` extensions require
exporting a standalone 3D cube with supported domain metadata first.

Default limits are side length 2–129, 64 MiB of RGB float entries, 128 MiB input
bytes and 16 KiB per line. Limits are checked before reserving the entry array,
with overflow protection. CPU callers may supply custom `Limits`; GPU uploads
use the default resource budget plus actual 3D/2D texture limits. CPU, candidate
and GPU copies coexist during a transactional load; budget for that peak memory.

GPU storage is **RGB16F** for 3D textures, RGBA16F for modern atlases. ES2 selects
filterable RGBA half-float, then RGBA float, using the available extensions.
No imported LUT is silently reduced to 8-bit. `Settings::allow8BitFallback=true`
permits a final RGBA8 atlas on ES2 only; out-of-range LUT entries still fail.
Query `getBackend()`, `getStorageFormat()` and `isQuantized()` after setup.
`Settings::backend` can force `Atlas2D` on any supported context for comparison;
`Auto` selects 3D on ES3/desktop and atlas on ES2. Clear before changing settings.
ES 3/WebGL 2 allow linear filtering
of half-float LUT textures without requesting float32 filtering extensions.
Uploads fail clearly on allocation/format errors; half-float rejects values
outside ±65504. The ES2 float32 extension path retains binary32 values.
GPU input-domain spans must be normal positive float32 values.
Binary16 introduces rounding (and very small values may underflow); CPU entries
and export retain binary32 precision. Hardware trilinear sampling uses
`(clamp((rgb-min)/(max-min))*(N-1)+0.5)/N` with edge clamp on all axes. There is no
power-of-two restriction and no tetrahedral interpolation. Normalized destination
formats clamp output; use a floating destination if extended output is needed.

## Built-in preset library

40 presets are available immediately after `setup()`. Identity remains the safe
default, strength starts at 1, and all LUTs default to 33³. `setPreset()` preserves
the caller's strength. Six original utility/cinematic looks and ten original
underwater looks are joined by 24
**unofficial Instagram-style colour looks**, adapted from Yan Zhu's MIT-licensed
[Instagram.css](https://github.com/picturepan2/instagram.css). They are not official
Instagram LUTs. No Adobe/Photoshop proprietary profiles are bundled.

```cpp
// A built-in social look, no asset copying or file path required:
grade.setPreset(ofxGameLUT::Preset::SocialClarendon);
grade.setStrength(0.75f);

// Use this catalogue for your own menu / parameter dropdown:
for (const auto & look : ofxGameLUT::getPresets()) {
    ofLogNotice() << look.name << " | " << look.category << " | " << look.description;
    // look.preset, look.recommendedStrength
}
// CPU-only catalogue: ofxGameLUTCPU::Data::presets()
```

The Social set includes 1977, Aden, Amaro, Ashby, Brannan, Brooklyn, Charmes,
Clarendon, Crema, Dogpatch, Gingham, Inkwell, Juno, Lark, LoFi, Ludwig, Maven,
Moon, Reyes, Skyline, Stinson, Valencia, Walden and Willow. Prefix the name with
`Social` for the enum, e.g. `SocialInkwell`. This naming identifies the open-source
inspiration, not affiliation or a promise to match an Instagram app version.

These recipes translate CSS sepia, hue rotation, saturation, brightness,
contrast/grayscale and uniform colour overlays into a 3D LUT. Uniform overlays
are applied first; ordered colour operations follow, with clamping after each.
Recipes requiring radial/linear gradients were excluded rather than baking
spatial effects into a LUT. 33³ interpolation and RGB16F storage introduce small
approximation errors. Transparent inputs follow this addon's alpha semantics,
which differ from a CSS element composited over a browser backdrop.

`getPresets()` exposes stable enum IDs, names, categories, descriptions and a
suggested strength. Suggestions are metadata, not automatic changes. Build-time
code and small recipe tables generate LUTs on demand; only the selected LUT is
uploaded, with no full-library GPU allocation or file-install requirement.

### Underwater looks

All ten are original creative looks for display-referred sRGB, available in the
**Underwater** catalogue category and the private example's ofxImGui filter.
The defaults below are suggested strengths; `setPreset()` keeps your strength.

| Preset (prefix `Underwater`) | Look | Suggested strength |
|---|---|---:|
| Blue | Clear ocean blue, cyan highlights | .75 |
| Green | Cool green coastal water | .70 |
| DeepOcean | Dark cobalt, restrained reds | .85 |
| Tropical | Bright turquoise, warm subject colours | .70 |
| Lagoon | Soft mint and aquamarine | .75 |
| Kelp | Dark olive-green forest | .80 |
| Arctic | Pale, desaturated icy blue | .75 |
| Abyss | Very dark midnight blue | .90 |
| Reef | Vivid blue with retained warm coral colours | .70 |
| NightDive | Dark cyan-green mood | .85 |

```cpp
grade.setPreset(ofxGameLUT::Preset::UnderwaterDeepOcean);
grade.setStrength(0.85f);
```

These set the mood of a rendered scene or an already prepared image. For actual
dive footage, prepare exposure/white balance and the source colour space first.
They do not infer depth, recover absent red detail or compensate for changing
lighting. Fog, depth-dependent absorption, caustics and particles belong in the
scene rendering, outside a colour LUT. NightDive and Abyss add no artificial glow.

The original mathematical recipe is in `waterRecipes` / `applyWater` in
`src/ofxGameLUTData.cpp`. For input `c`, compute luminance `Y` with weights
(.2126,.7152,.0722), saturation `v=clamp(Y+s*(c-Y))`, then contrast
`v += k*v*(1-v)*(2*v-1)`. Multiply by per-look brightness and channel gains;
add `4*Y*(1-Y)*((1-Y)*shadow+Y*highlight)`. Blend back the input using a continuous
warm mask `warmProtection*clamp(2*(R-max(G,B)))`, then clamp each channel.
Black remains black; channel gains deliberately tint bright neutrals. The table
defines every parameter, independently of GL, and the existing exporter regenerates
the same 33³ cubes deterministically.

### Photoshop and custom collections

The `.cube` loader works with user-supplied collections, including custom grades
[exported from Photoshop](https://helpx.adobe.com/photoshop/desktop/save-and-export/export-files-to-different-formats/export-color-lookup-tables.html).
Choose CUBE, a 33-point grid and display-referred sRGB when creating a compatible
custom look. Import it with `grade.loadCube("looks/my-look.cube")`, or drop a cube
into `example-basic`. Export availability is not redistribution permission for
Adobe's bundled profiles; [Adobe terms](https://www.adobe.com/legal/terms.html)
restrict stand-alone Content File distribution. Supplied `.look`, `.3dl`, ICC or
Camera Raw profiles require conversion outside this addon and are not cube files.
See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for the exact source commit,
MIT notice and decisions about redistribution.

### Original cinematic transforms

The original six are mathematical looks, **not official Matrix, IMAX, Kodak or
camera-manufacturer LUTs**. No proprietary LUTs or third-party media are included.
All use a 33³ grid by default (optional side argument to `setPreset`/`generate`).

For input `c`, calculate `Y=dot(c,(0.2126,0.7152,0.0722))`. With parameters below,
for each channel: `v=clamp(Y+s*(c-Y),0,1)`, then
`v += k*v*(1-v)*(2*v-1)`, then
`v += 4*Y*(1-Y)*((1-Y)*shadow+Y*highlight)`, finally clamp to `[0,1]`.
Identity bypasses these equations and returns the grid coordinates directly.

| Preset | s | k | shadow RGB | highlight RGB |
|---|---:|---:|---|---|
| SimulationGreen | .82 | .24 | (-.025,.065,-.012) | (.015,.018,-.025) |
| MachineBlue | .57 | .17 | (-.035,.005,.055) | (-.018,.008,.025) |
| LargeFormatNatural | .94 | -.12 | (0,0,0) | (0,0,0) |
| LargeFormatEpic | 1.06 | .32 | (-.025,.008,.035) | (.035,.012,-.025) |
| PrintWarm | .90 | .20 | (.016,-.006,-.025) | (.035,.012,-.035) |

SimulationGreen adds green shadows/midtones and restrains blue; MachineBlue is
cold/desaturated steel. LargeFormatNatural reduces saturation/contrast gently;
LargeFormatEpic adds contrast and warm/cool separation. PrintWarm warms the
print-inspired curve. These are artistic display transforms, not film/camera models.

```sh
c++ -std=c++17 -Isrc src/ofxGameLUTData.cpp tools/export_presets.cpp -o /tmp/export-presets
mkdir -p /tmp/game-lut-presets
/tmp/export-presets /tmp/game-lut-presets
./tests/run_cpu.sh
make -C example-gpuValidation -j4 Release
(cd example-gpuValidation/bin && ./example-gpuValidation.app/Contents/MacOS/example-gpuValidation)
python3 tests/compile_targets.py ios
python3 tests/compile_targets.py emscripten
```

The exporter writes all 40 looks and includes the Social MIT notice on Social
exports. Original underwater/cinematic exports carry the addon's MIT notice.
To export only the underwater collection:

```sh
mkdir -p /tmp/underwater-luts
/tmp/export-presets /tmp/underwater-luts Underwater
```
Export uses classic locale, red-fastest order and float round-trip precision;
identical inputs/toolchain yield deterministic files. No GL is needed. The GPU
validator is allowed to read back pixels solely for testing; see
[VALIDATION.md](VALIDATION.md). Research/provenance decisions are in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
