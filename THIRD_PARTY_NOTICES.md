# Research and provenance

The original six cinematic/utility presets, ten underwater presets, parser and GPU implementation were
independently written for ofxGameLUT. The Social preset recipes are adapted from
the MIT-licensed Instagram.css project described below. No external addon runtime
dependencies, proprietary LUTs or third-party media are included in the public
addon. The root MIT licence and Dan Rosser copyright are preserved verbatim.
The ignored, private `example_matrix` folder is outside this public distribution.

The public `example-matrix` uses `bin/data/lobby-neutral.png`, an original
AI-generated fictional sci-fi lobby created for this project with the built-in
image_gen tool on 27 November 2026. No film frame, actor photo or other image was
provided as a reference. The artwork is distributed under the root project MIT
licence; its exact prompt and actual dimensions are in `example-matrix/ARTWORK.md`.
The example's ofxImGui UI adapts this project's own private study code; the film
image and approximate neutralisation shader are not included. ofxImGui remains
an external example-only dependency, with its own upstream licence; its code is
not copied into the addon.

The following exact source snapshots were inspected before implementation:

| Project / commit | Files reviewed | Decision |
|---|---|---|
| [roymacdonald/ofxLUT](https://github.com/roymacdonald/ofxLUT/tree/a1a60f86bfa6e17294292a9a6885ad96c0e5571c) `a1a60f86bfa6e17294292a9a6885ad96c0e5571c` | `src/ofxLUT.cpp`, `src/ofxLUT.h`, `README.markdown` | Fixed 32³ CPU parser skips headers; no repository licence located in this snapshot. No copying. New bounded parser and full trilinear reference. |
| [moebiussurfing/ofxGpuLutCube](https://github.com/moebiussurfing/ofxGpuLutCube/tree/e4b4e26c767d161d0717db9276b2ec193c4e2642) `e4b4e26c767d161d0717db9276b2ec193c4e2642` | `src/ofxGpuLutCube.{h,cpp}`, example `bin/data/ofxGpuLutCube/Shaders/lut_filter.{vert,frag}`, `license.md` | Repository MIT © 2020 moebiussurfing (manu molina). Helpful capture workflow reference; uses GUI dependency, global ARB toggles and power-of-two restriction. Shader/source comments identify inherited HUBRIS material whose permission is unclear. Independently implemented all functionality; no inherited shader or bundled LUT/media copied. |
| [yasuhirohoshino/ofxGpuLut](https://github.com/yasuhirohoshino/ofxGpuLut/tree/11befa80dd6612ccbd8fb04a4345e914b0c4d2a7) `11befa80dd6612ccbd8fb04a4345e914b0c4d2a7` | `src/ofxGpuLut.{h,cpp}`, `LICENSE` | MIT © 2015 Yasuhiro Hoshino. Atlas lookup/alpha-preserving shader and shader-only begin/end reviewed. Atlas quantization and fixed 64-size lookup unsuitable here. New sampler3D pass and capture API; no code copied. |
| [youandhubris/GPU-LUT-OpenFrameworks](https://github.com/youandhubris/GPU-LUT-OpenFrameworks/tree/37f85636a1e82469656d3da1fe6aed8f8b022498) `37f85636a1e82469656d3da1fe6aed8f8b022498` | `src/ofApp.cpp`, `bin/data/lut_filter.{vert,frag}`, `README.md` | Raw GL 3D texture layout and texel-centre sampling reviewed. No repository licence located; shader credits GPU Gems 2 and source references Game Programming Wiki. No copying. Derived texel-centre mapping independently from normalized texture sampling semantics. |

The local openFrameworks checkout at
`9aaf66cfd3da16dd91424df9147117845bce56e1` was also inspected:
`examples/graphics/lutFilterExample/src/ofApp.cpp`,
`examples/ios/iosES3ShaderExample/src/main.mm`,
`libs/openFrameworks/gl/ofTexture.{h,cpp}`, `ofFbo.{h,cpp}`,
`ofShader.{h,cpp}`, `ofGLProgrammableRenderer.cpp`,
`libs/openFrameworks/utils/ofMatrixStack.cpp`,
`libs/openFrameworks/utils/ofConstants.h` and standard make templates.
The LUT example is a fixed 32³ CPU implementation and its bundled LUTs have not
been imported. Public API usage follows oF conventions. Source orientation is
implemented using the documented texture extent/flip metadata and the current
render surface's flip state. No oF implementation code was copied.

The ES2 atlas packing, interpolation shaders, half-float conversion and state
guards were independently implemented. The iOS project metadata, xcconfig,
Info.plist, prefix header, scheme and launch storyboard in `example_opengles`
are adapted from `scripts/templates/ios` in the local openFrameworks commit
`8472bd648c907da8fcd82060e16722b4c6cf50ce`. Addon source references, ES version
settings and validation were added; unused media, permissions and launch artwork
were removed. MIT copyright (c) 2025 openFrameworks Community; full required
notice: `licenses/openFrameworks-MIT.txt`. No bundled LUT or image was copied.

The `.cube` ordering and texel-centre coordinate formula implement format/API
behaviour. The original six transforms remain independently authored. No code
from the four LUT addons above is copied. openFrameworks and its libraries retain
their own licences in the host installation.

## Social recipes adapted from Instagram.css

Source: https://github.com/picturepan2/instagram.css

Pinned commit: `b08f80f0578926e24ad195a26bdc0fc7f46749da`.

Adapted files: `src/ofxGameLUTData.cpp` (the `socialRecipes` parameter table and
RGB implementation of the selected recipes); the generated `.cube` exports of
Social presets are derived from the same recipes. Metadata in
`src/ofxGameLUTData.h` / `Data::presets()` identifies these unofficial adaptations.
No source photos, web UI or proprietary Instagram code/assets are included.

Upstream source files under `src/`: `_1977.scss`, `_aden.scss`, `_amaro.scss`,
`_ashby.scss`, `_brannan.scss`, `_brooklyn.scss`, `_charmes.scss`, `_clarendon.scss`,
`_crema.scss`, `_dogpatch.scss`, `_gingham.scss`, `_inkwell.scss`, `_juno.scss`,
`_lark.scss`, `_lofi.scss`, `_ludwig.scss`, `_maven.scss`, `_moon.scss`, `_reyes.scss`,
`_skyline.scss`, `_stinson.scss`, `_valencia.scss`, `_walden.scss`, `_willow.scss`.

Changes: translated ordered CSS colour operations and uniform blend overlays into
GL-independent RGB functions sampled into a 33³ LUT. Overlay precedes filtering,
matching the source element's composition. The implementation clamps after each
colour operation. These are approximations to the open-source CSS looks, not
certified matches to Instagram's filters or pixel-identical browser rendering.
Only recipes with no spatial gradients were selected. Source alpha continues to
be preserved by the addon's existing alpha contract.

Filter and blend formulae were implemented from the public specifications:
https://www.w3.org/TR/filter-effects-1/ and
https://www.w3.org/TR/compositing-1/ . No specification prose/code was copied.

The full upstream MIT notice is also retained in `licenses/instagram.css-MIT.txt`
and must accompany redistributed Social exports:

```text
MIT License

Copyright (c) 2017 Yan Zhu

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## Photoshop bundled profiles

Adobe's default LUT/profile files are not redistributed. No separate grant for
redistributing those files as this addon's stand-alone LUT assets was established.
Adobe general terms section 3.6 restrict stand-alone Content File distribution:
https://www.adobe.com/legal/terms.html . This does not prevent use of the addon's
`.cube` loader with files the caller is entitled to use. Custom Photoshop grades
can be exported as CUBE using Adobe's documented workflow:
https://helpx.adobe.com/photoshop/desktop/save-and-export/export-files-to-different-formats/export-color-lookup-tables.html

`.look`, `.3dl`, ICC and Camera Raw profiles are not `.cube` files and are not
parsed by this first release. The addon does not extract files from Adobe apps.
