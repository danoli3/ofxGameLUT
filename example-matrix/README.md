# Matrix-inspired LUT mockup

Public desktop example using an original AI-generated fictional sci-fi lobby.
The bundled image is a neutral-coloured illustration, used directly as the source
for the green SimulationGreen look. It is not a film still or recovered camera
original. See [ARTWORK.md](ARTWORK.md) for the exact generation prompt.

![Original AI lobby on the left, SimulationGreen LUT on the right, with ofxImGui controls](preview.png)

Requires `ofxImGui` beside this addon in `openFrameworks/addons`. The core addon
has no GUI dependency. This example targets desktop programmable GL3.2+.

```sh
make -C example-matrix -j4 Release
(cd example-matrix/bin && ./example-matrix.app/Contents/MacOS/example-matrix)
```

- Drag the divider; choose Source, Graded or Split in the ofxImGui panel.
- Search all 40 presets, or filter Film, Social and Underwater.
- Strength uses three decimal places and supports typed input. Default applies
  the selected look's suggested strength. Shift +/- changes strength by .001.
- Tab toggles controls; [ / ] cycles looks; space cycles views; F is fullscreen.
- Drop an image, video or `.cube`, or pass a media path as the first argument.
  R restores the bundled mockup. P pauses video.

Controls draw after grading. Retina is enabled; image layout uses logical points
and GPU drawing uses physical pixels. The original and graded views sample the
same external texture directly, without a per-frame staging FBO or pixel readback.
The image and built-in looks use display-referred sRGB code values.

Optional developer smoke run (the screenshot readback is test-only):

```sh
OFX_GAME_LUT_SMOKE=1 OFX_GAME_LUT_SNAPSHOT=1 \
  example-matrix/bin/example-matrix.app/Contents/MacOS/example-matrix
```

The separate local `example_matrix` study and its film media stay excluded from Git.
