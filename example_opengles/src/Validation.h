#pragma once
#include "ofxGameLUT.h"
#include <cmath>
#include <stdexcept>
#ifdef TARGET_EMSCRIPTEN
#include <emscripten.h>
#endif

// Opt-in test only. Pixel readback is never used by the normal example/addon.
inline bool validateGLES() {
    const auto check = [](bool ok, const std::string &why) {
        if (!ok)
            throw std::runtime_error(why);
    };
    const auto allocate = [](ofFbo &f, int w, int h) {
        ofFboSettings s;
        s.width = w;
        s.height = h;
        s.textureTarget = GL_TEXTURE_2D;
        s.internalformat = GL_RGBA;
        s.numSamples = 0;
        f.allocate(s);
    };
    const auto read = [](ofFbo &f) {
        ofPixels p;
        p.allocate(f.getWidth(), f.getHeight(), OF_PIXELS_RGBA);
        GLint previous;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previous);
        glBindFramebuffer(GL_FRAMEBUFFER, f.getIdDrawBuffer());
        glReadPixels(0, 0, f.getWidth(), f.getHeight(), GL_RGBA, GL_UNSIGNED_BYTE, p.getData());
        glBindFramebuffer(GL_FRAMEBUFFER, previous);
        return p;
    };
    std::string report;
    bool passed = false;
    try {
        constexpr int w = 7, h = 5;
        int cases = 0;
        float worst = 0;
        ofPixels pixels;
        pixels.allocate(w, h, OF_PIXELS_RGBA);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                pixels.setColor(
                    x, y,
                    ofColor(15 + x * 33, 25 + y * 44, 20 + (x + 2 * y) * 13, 35 + (x + y) * 17));
        pixels.setColor(0, 0, ofColor(0, 0, 0, 0));
        ofTexture source;
        ofTextureData td;
        td.width = w;
        td.height = h;
        td.glInternalFormat = GL_RGBA;
        td.textureTarget = GL_TEXTURE_2D;
        source.allocate(td);
        source.loadData(pixels);
        source.setTextureMinMagFilter(GL_NEAREST, GL_NEAREST);
        ofFbo output;
        allocate(output, w, h);
        ofxGameLUTCPU::Data diagnostic;
        std::string error;
        check(ofxGameLUTCPU::Data::generate(ofxGameLUT::Preset::Identity, diagnostic, error, 17),
              error);
        diagnostic.domainMin = {{-.1f, .05f, -.2f}};
        diagnostic.domainMax = {{1.1f, 1.2f, 1.3f}};
        for (auto &v : diagnostic.values) {
            const auto c = v;
            v = {{.1f + .6f * c[1], .05f + .7f * c[2], .15f + .5f * c[0]}};
        }
        for (auto backend : {ofxGameLUT::Backend::Auto, ofxGameLUT::Backend::Atlas2D}) {
            ofxGameLUT a, b;
            ofxGameLUT::Settings s;
            s.backend = backend;
            // Tests demand floating point; no silent precision downgrade.
            check(a.setup(s), a.getLastError());
            check(b.setup(s), b.getLastError());
            ofLogNotice("GLES validation")
                << glGetString(GL_VERSION) << " / "
                << (a.getBackend() == ofxGameLUT::Backend::Atlas2D ? "Atlas2D" : "Texture3D")
                << " / " << a.getStorageFormat();
            for (bool flip : {false, true})
                for (bool diag : {false, true})
                    for (float strength : {0.f, .4f, 1.f})
                        for (bool premult : {false, true}) {
                            // Interleave real oF VBO draws: a shader-only harness
                            // can miss client-array emulation corrupting VAO data.
                            ofSetColor(255);
                            ofDrawRectangle(-10, -10, 1, 1);
                            source.getTextureData().bFlipTexture = flip;
                            check(diag ? a.setLUT(diagnostic)
                                       : a.setPreset(ofxGameLUT::Preset::Identity),
                                  a.getLastError());
                            a.setStrength(strength);
                            a.setAlphaMode(premult ? ofxGameLUT::AlphaMode::Premultiplied
                                                   : ofxGameLUT::AlphaMode::Straight);
                            // Exercise caller state that the pass must restore.
                            glEnable(GL_SCISSOR_TEST);
                            glScissor(1, 1, 1, 1);
                            glColorMask(GL_FALSE, GL_TRUE, GL_FALSE, GL_TRUE);
                            GLint beforeFbo, beforeProgram, beforeActive, viewport[4];
                            glGetIntegerv(GL_FRAMEBUFFER_BINDING, &beforeFbo);
                            glGetIntegerv(GL_CURRENT_PROGRAM, &beforeProgram);
                            glActiveTexture(GL_TEXTURE3);
                            glGetIntegerv(GL_ACTIVE_TEXTURE, &beforeActive);
                            glGetIntegerv(GL_VIEWPORT, viewport);
                            check(a.process(source, output), a.getLastError());
                            GLint now, vp[4];
                            GLboolean mask[4];
                            glGetIntegerv(GL_FRAMEBUFFER_BINDING, &now);
                            check(now == beforeFbo, "Framebuffer state changed");
                            glGetIntegerv(GL_CURRENT_PROGRAM, &now);
                            check(now == beforeProgram, "Shader state changed");
                            glGetIntegerv(GL_ACTIVE_TEXTURE, &now);
                            check(now == beforeActive, "Active texture changed");
                            glGetIntegerv(GL_VIEWPORT, vp);
                            check(std::equal(vp, vp + 4, viewport), "Viewport changed");
                            glGetBooleanv(GL_COLOR_WRITEMASK, mask);
                            check(!mask[0] && mask[1] && !mask[2] && mask[3] &&
                                      glIsEnabled(GL_SCISSOR_TEST),
                                  "Draw flags changed");
                            glDisable(GL_SCISSOR_TEST);
                            glColorMask(1, 1, 1, 1);
                            glActiveTexture(GL_TEXTURE0);
                            const auto actual = read(output);
                            for (int y = 0; y < h; ++y)
                                for (int x = 0; x < w; ++x) {
                                    const auto c = pixels.getColor(x, flip ? h - 1 - y : y);
                                    const float alpha = c.a / 255.f;
                                    ofxGameLUTCPU::RGB rgb{{c.r / 255.f, c.g / 255.f, c.b / 255.f}},
                                        expected = rgb;
                                    if (strength > 0) {
                                        if (premult)
                                            for (auto &v : rgb)
                                                v = alpha > 0 ? v / alpha : 0;
                                        const auto graded = a.getLUT().sample(rgb);
                                        for (int k = 0; k < 3; ++k)
                                            expected[k] =
                                                (rgb[k] * (1 - strength) + graded[k] * strength) *
                                                (premult ? alpha : 1.f);
                                    }
                                    const auto got = actual.getColor(x, y);
                                    for (int k = 0; k < 3; ++k) {
                                        const float delta =
                                            std::abs(got[k] / 255.f - ofClamp(expected[k], 0, 1));
                                        worst = std::max(worst, delta);
                                        check(delta <= 2.f / 255.f,
                                              "CPU/GPU mismatch: case=" + ofToString(cases) +
                                                  " delta=" + ofToString(delta));
                                    }
                                    check(got.a == c.a, "Alpha changed");
                                }
                            ++cases;
                        }
            check(!a.process(output.getTexture(), output), "Feedback accepted");
            output.begin();
            check(!a.draw(output.getTexture(), 0, 0, w, h), "Draw feedback accepted");
            output.end();
            const auto old = a.getLUT().values;
            auto bad = diagnostic;
            bad.values.pop_back();
            check(!a.setLUT(bad) && a.getLUT().values == old, "Failed upload destroyed LUT");
            source.getTextureData().bFlipTexture = false;
            a.setAlphaMode(ofxGameLUT::AlphaMode::Straight);
            a.setStrength(1);
            for (unsigned size : {17u, 33u, 65u}) {
                check(a.setPreset(ofxGameLUT::Preset::Identity, size), a.getLastError());
                check(a.process(source, output), a.getLastError());
                const auto actual = read(output);
                for (std::size_t i = 0; i < pixels.size(); ++i)
                    check(std::abs(int(pixels[i]) - int(actual[i])) <= 1,
                          "Identity size/orientation mismatch");
            }
            for (const auto &info : ofxGameLUT::getPresets()) {
                check(a.setPreset(info.preset), a.getLastError());
                check(a.process(source, output), a.getLastError());
                const auto actual = read(output);
                for (int y = 0; y < h; ++y)
                    for (int x = 0; x < w; ++x) {
                        const auto c = pixels.getColor(x, y), got = actual.getColor(x, y);
                        const auto expected =
                            a.getLUT().sample({{c.r / 255.f, c.g / 255.f, c.b / 255.f}});
                        for (int k = 0; k < 3; ++k) {
                            const float delta = std::abs(got[k] / 255.f - expected[k]);
                            worst = std::max(worst, delta);
                            check(delta <= 2.f / 255.f,
                                  std::string("Preset mismatch: ") + info.name);
                        }
                        check(got.a == c.a, "Preset alpha changed");
                    }
                ++cases;
            }
            check(a.setLUT(diagnostic), a.getLastError());
            b.setStrength(0);
            ofFbo other;
            allocate(other, w, h);
            check(a.process(source, output) && b.process(source, other),
                  "Independent views failed");
            const auto first = read(output), second = read(other);
            check(!std::equal(first.begin(), first.end(), second.begin()), "Instances share state");
            allocate(other, 11, 9);
            check(a.process(source, other), "Resize failed");
            check(a.begin(w, h), a.getLastError());
            ofClear(42, 81, 123, 255);
            check(a.end(), a.getLastError());
            check(a.process(a.getCapture().getTexture(), output), "Capture processing failed");
            check(glGetError() == GL_NO_ERROR, "GL error after validation");
        }
        report = "PASS " + ofToString(cases) +
                 " GLES GPU cases; max RGB error=" + ofToString(worst, 7) +
                 "; tolerance=2/255; alpha exact; state, feedback, resize, capture, independent "
                 "instances";
        passed = true;
    } catch (const std::exception &e) {
        report = std::string("FAIL ") + e.what();
    }
    ofLogNotice("GLES validation") << report;
#ifdef TARGET_EMSCRIPTEN
    EM_ASM(
        {
            const p = document.createElement('pre');
            p.id = 'lut-validation';
            p.textContent = UTF8ToString($0);
            document.body.appendChild(p);
        },
        report.c_str());
#endif
    return passed;
}
