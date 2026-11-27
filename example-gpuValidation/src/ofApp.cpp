#include "ofApp.h"
#include <cmath>
#include <stdexcept>
namespace {
void require(bool ok, const std::string &message) {
    if (!ok)
        throw std::runtime_error(message);
}
void allocate(ofFbo &f, int w, int h) {
    ofFboSettings s;
    s.width = w;
    s.height = h;
    s.textureTarget = GL_TEXTURE_2D;
    s.internalformat = GL_RGBA8;
    s.numSamples = 0;
    f.allocate(s);
}
// Raw readback exists only in this validation example, never in the addon.
ofPixels read(ofFbo &f) {
    ofPixels pixels;
    pixels.allocate(f.getWidth(), f.getHeight(), OF_PIXELS_RGBA);
    GLint previous;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previous);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, f.getIdDrawBuffer());
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glReadPixels(0, 0, f.getWidth(), f.getHeight(), GL_RGBA, GL_UNSIGNED_BYTE, pixels.getData());
    glBindFramebuffer(GL_READ_FRAMEBUFFER, previous);
    return pixels;
}
} // namespace
void ofApp::setup() {
    int status = 0;
    for (auto backend : {ofxGameLUT::Backend::Texture3D, ofxGameLUT::Backend::Atlas2D}) {
        try {
            ofxGameLUT::Settings settings;
            settings.backend = backend;
            ofxGameLUT a, b;
            require(a.setup(settings), a.getLastError());
            require(b.setup(settings), b.getLastError());
            ofLogNotice() << "Backend="
                          << (backend == ofxGameLUT::Backend::Atlas2D ? "Atlas2D" : "Texture3D")
                          << " GPU validation GL=" << glGetString(GL_VERSION)
                          << ", GLSL=" << glGetString(GL_SHADING_LANGUAGE_VERSION);
            constexpr int w = 7, h = 5;
            ofPixels pixels;
            pixels.allocate(w, h, OF_PIXELS_RGBA);
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x)
                    pixels.setColor(x, y,
                                    ofColor(15 + x * 33, 25 + y * 44, 20 + (x + 2 * y) * 13,
                                            35 + (x + y) * 17));
            pixels.setColor(0, 0, ofColor(0, 0, 0, 0));
            ofxGameLUTCPU::Data diagnostic;
            std::string error;
            require(
                ofxGameLUTCPU::Data::generate(ofxGameLUT::Preset::Identity, diagnostic, error, 17),
                error);
            diagnostic.domainMin = {{-.1f, .05f, -.2f}};
            diagnostic.domainMax = {{1.1f, 1.2f, 1.3f}};
            for (auto &v : diagnostic.values) {
                auto c = v;
                v = {{.1f + .6f * c[1], .05f + .7f * c[2], .15f + .5f * c[0]}};
            }
            int cases = 0;
            float worst = 0;
            std::vector<GLenum> targets{GL_TEXTURE_2D};
#ifndef TARGET_OPENGLES
            targets.push_back(GL_TEXTURE_RECTANGLE);
#endif
            ofFbo output;
            allocate(output, w, h);
            for (auto target : targets) {
                ofTexture source;
                ofTextureData td;
                td.width = w;
                td.height = h;
                td.glInternalFormat = GL_RGBA8;
                td.textureTarget = target;
                source.allocate(td);
                source.loadData(pixels);
                source.setTextureMinMagFilter(GL_NEAREST, GL_NEAREST);
                for (bool flip : {false, true})
                    for (bool diag : {false, true})
                        for (float strength : {0.f, .4f, 1.f})
                            for (bool premult : {false, true}) {
                                source.getTextureData().bFlipTexture = flip;
                                if (diag)
                                    require(a.setLUT(diagnostic), a.getLastError());
                                else
                                    require(a.setPreset(ofxGameLUT::Preset::Identity),
                                            a.getLastError());
                                a.setStrength(strength);
                                a.setAlphaMode(premult ? ofxGameLUT::AlphaMode::Premultiplied
                                                       : ofxGameLUT::AlphaMode::Straight);
                                require(a.process(source, output), a.getLastError());
                                auto actual = read(output);
                                // oF FBO capture has bFlipTexture=false in this checkout. A source
                                // flagged flipped reverses raw row order during process.
                                for (int y = 0; y < h; ++y)
                                    for (int x = 0; x < w; ++x) {
                                        auto c = pixels.getColor(x, flip ? h - 1 - y : y);
                                        float alpha = c.a / 255.f;
                                        ofxGameLUTCPU::RGB rgb{
                                            {c.r / 255.f, c.g / 255.f, c.b / 255.f}},
                                            expected = rgb;
                                        if (strength > 0) {
                                            if (premult)
                                                for (auto &channel : rgb)
                                                    channel = alpha > 0 ? channel / alpha : 0;
                                            auto graded = a.getLUT().sample(rgb);
                                            for (int k = 0; k < 3; ++k)
                                                expected[k] = (rgb[k] * (1 - strength) +
                                                               graded[k] * strength) *
                                                              (premult ? alpha : 1.f);
                                        }
                                        auto got = actual.getColor(x, y);
                                        for (int k = 0; k < 3; ++k) {
                                            float delta = std::abs(got[k] / 255.f -
                                                                   ofClamp(expected[k], 0, 1));
                                            worst = std::max(worst, delta);
                                            require(delta <= 2.f / 255.f,
                                                    "CPU/GPU RGB mismatch: target=" +
                                                        ofToString(target) +
                                                        " flip=" + ofToString(flip) +
                                                        " diagnostic=" + ofToString(diag) +
                                                        " strength=" + ofToString(strength) +
                                                        " at " + ofToString(x) + "," +
                                                        ofToString(y) +
                                                        " channel=" + ofToString(k) +
                                                        " got=" + ofToString(got[k]) +
                                                        " expected=" + ofToString(expected[k]));
                                        }
                                        require(got.a == c.a, "Alpha was changed");
                                    }
                                ++cases;
                            }
                require(!a.process(output.getTexture(), output), "Feedback accepted");
                // Direct draw must reject active-FBO feedback as well.
                output.begin();
                require(!a.draw(output.getTexture(), 0, 0, w, h), "Draw feedback accepted");
                output.end();
                // Failure preserves previously usable LUT.
                auto old = a.getLUT().values;
                auto bad = diagnostic;
                bad.values.pop_back();
                require(!a.setLUT(bad) && a.getLUT().values == old, "Failed upload destroyed LUT");
                bad = diagnostic;
                bad.values[0][0] = 70000;
                require(!a.setLUT(bad) && a.getLUT().values == old, "Range failure destroyed LUT");
                // Two instances, different LUTs, shared input.
                require(a.setLUT(diagnostic), a.getLastError());
                a.setAlphaMode(ofxGameLUT::AlphaMode::Straight);
                a.setStrength(1);
                b.setStrength(0);
                ofFbo other;
                allocate(other, w, h);
                require(a.process(source, output) && b.process(source, other),
                        "Independent process failed");
                auto first = read(output), second = read(other);
                require(!std::equal(first.begin(), first.end(), second.begin()),
                        "Instances unexpectedly share grading state");
                allocate(output, 11, 9);
                require(a.process(source, output), "Resize failed");
                require(read(output).getWidth() == 11, "Wrong resized output");
                allocate(output, w, h);
            }
            // Identity at additional supported sizes; FBO-to-FBO orientation.
            ofFbo captured, identityOutput;
            allocate(captured, w, h);
            allocate(identityOutput, w, h);
            captured.begin();
            ofClear(12, 30, 220, 0);
            ofSetColor(160, 40, 80, 128);
            ofDisableAlphaBlending();
            ofDrawRectangle(0, 0, 3, 2);
            captured.end();
            auto raw = read(captured);
            a.setAlphaMode(ofxGameLUT::AlphaMode::Straight);
            a.setStrength(1);
            for (auto size : {17u, 65u}) {
                require(a.setPreset(ofxGameLUT::Preset::Identity, size), a.getLastError());
                require(a.process(captured.getTexture(), identityOutput), a.getLastError());
                auto graded = read(identityOutput);
                for (std::size_t i = 0; i < raw.size(); ++i)
                    require(std::abs(int(raw[i]) - int(graded[i])) <= 1,
                            "FBO identity/orientation mismatch");
            }
            // Catalogue-wide GPU regression, including extended social colour curves.
            captured.begin();
            ofDisableAlphaBlending();
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x) {
                    ofSetColor(pixels.getColor(x, y));
                    ofDrawRectangle(x, y, 1, 1);
                }
            captured.end();
            raw = read(captured);
            int presetCases = 0;
            for (const auto &info : ofxGameLUT::getPresets()) {
                require(a.setPreset(info.preset), a.getLastError());
                require(a.getStrength() == 1.f, "setPreset changed caller strength");
                require(a.process(captured.getTexture(), identityOutput), a.getLastError());
                auto graded = read(identityOutput);
                for (int y = 0; y < h; ++y)
                    for (int x = 0; x < w; ++x) {
                        const auto c = raw.getColor(x, y), got = graded.getColor(x, y);
                        auto expected =
                            a.getLUT().sample({{c.r / 255.f, c.g / 255.f, c.b / 255.f}});
                        for (int k = 0; k < 3; ++k) {
                            float delta = std::abs(got[k] / 255.f - expected[k]);
                            worst = std::max(worst, delta);
                            require(delta <= 2.f / 255.f,
                                    std::string("Preset CPU/GPU mismatch: ") + info.name);
                        }
                        require(got.a == c.a, std::string("Preset changed alpha: ") + info.name);
                    }
                ++presetCases;
            }
            // Upload ignores a caller's PBO and nondefault pixel layout, then restores them.
            GLuint unpackBuffer;
            glGenBuffers(1, &unpackBuffer);
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, unpackBuffer);
            glBufferData(GL_PIXEL_UNPACK_BUFFER, 64, nullptr, GL_STATIC_DRAW);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 8);
            glPixelStorei(GL_UNPACK_ROW_LENGTH, 3);
            glPixelStorei(GL_UNPACK_IMAGE_HEIGHT, 2);
            glPixelStorei(GL_UNPACK_SKIP_PIXELS, 1);
            glPixelStorei(GL_UNPACK_SKIP_ROWS, 1);
            glPixelStorei(GL_UNPACK_SKIP_IMAGES, 1);
#ifndef TARGET_OPENGLES
            glPixelStorei(GL_UNPACK_SWAP_BYTES, GL_TRUE);
#endif
            require(a.setLUT(diagnostic), a.getLastError());
            GLint restored = 0;
            glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &restored);
            require(GLuint(restored) == unpackBuffer, "Unpack buffer not restored");
            glGetIntegerv(GL_UNPACK_ALIGNMENT, &restored);
            require(restored == 8, "Unpack alignment not restored");
            for (auto key : {GL_UNPACK_ROW_LENGTH, GL_UNPACK_IMAGE_HEIGHT, GL_UNPACK_SKIP_PIXELS,
                             GL_UNPACK_SKIP_ROWS, GL_UNPACK_SKIP_IMAGES}) {
                glGetIntegerv(key, &restored);
                require(restored == (key == GL_UNPACK_ROW_LENGTH     ? 3
                                     : key == GL_UNPACK_IMAGE_HEIGHT ? 2
                                                                     : 1),
                        "Unpack layout not restored");
                glPixelStorei(key, 0);
            }
#ifndef TARGET_OPENGLES
            glGetIntegerv(GL_UNPACK_SWAP_BYTES, &restored);
            require(restored == GL_TRUE, "Unpack byte swapping not restored");
            glPixelStorei(GL_UNPACK_SWAP_BYTES, GL_FALSE);
#endif
            glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
            glDeleteBuffers(1, &unpackBuffer);
            // Active state and custom program are restored, including sampler overrides.
            GLuint samplers[2];
            glGenSamplers(2, samplers);
            glBindSampler(0, samplers[0]);
            glBindSampler(1, samplers[1]);
            ofShader caller;
#ifdef TARGET_OPENGLES
            std::string prefix = "#version 300 es\nprecision highp float;\n";
#else
            std::string prefix = "#version 150\n";
#endif
            require(caller.setupShaderFromSource(
                        GL_VERTEX_SHADER,
                        prefix + "in vec4 position; void main(){gl_Position=position;}") &&
                        caller.setupShaderFromSource(
                            GL_FRAGMENT_SHADER,
                            prefix + "out vec4 color; void main(){color=vec4(1.0);}") &&
                        caller.linkProgram(),
                    "Caller shader setup failed");
            ofFbo stateOutput;
            allocate(stateOutput, w, h);
            caller.begin();
            glEnable(GL_BLEND);
            glEnable(GL_DEPTH_TEST);
            glEnable(GL_CULL_FACE);
            glEnable(GL_SCISSOR_TEST);
            glEnable(GL_STENCIL_TEST);
            glColorMask(GL_FALSE, GL_TRUE, GL_FALSE, GL_TRUE);
            glActiveTexture(GL_TEXTURE3);
            GLint previousRead;
            glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previousRead);
            glBindFramebuffer(GL_READ_FRAMEBUFFER, captured.getIdDrawBuffer());
            glViewport(2, 3, 47, 39);
            GLint beforeProgram, beforeVao;
            glGetIntegerv(GL_CURRENT_PROGRAM, &beforeProgram);
            glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &beforeVao);
            require(b.process(output.getTexture(), stateOutput), b.getLastError());
            GLint after;
            glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &after);
            require(GLuint(after) == captured.getIdDrawBuffer(), "Read framebuffer not restored");
            GLint viewport[4];
            glGetIntegerv(GL_VIEWPORT, viewport);
            require(viewport[0] == 2 && viewport[1] == 3 && viewport[2] == 47 && viewport[3] == 39,
                    "Raw viewport not restored");
            glBindFramebuffer(GL_READ_FRAMEBUFFER, previousRead);
            ofViewport();
            glGetIntegerv(GL_CURRENT_PROGRAM, &after);
            require(after == beforeProgram, "Program not restored");
            glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &after);
            require(after == beforeVao, "VAO not restored");
            glGetIntegerv(GL_ACTIVE_TEXTURE, &after);
            require(after == GL_TEXTURE3, "Active texture not restored");
            require(glIsEnabled(GL_BLEND) && glIsEnabled(GL_DEPTH_TEST) &&
                        glIsEnabled(GL_CULL_FACE) && glIsEnabled(GL_SCISSOR_TEST) &&
                        glIsEnabled(GL_STENCIL_TEST),
                    "Enable flags not restored");
            GLboolean mask[4];
            glGetBooleanv(GL_COLOR_WRITEMASK, mask);
            require(!mask[0] && mask[1] && !mask[2] && mask[3], "Colour mask not restored");
            for (int i = 0; i < 2; ++i) {
                glActiveTexture(GL_TEXTURE0 + i);
                glGetIntegerv(GL_SAMPLER_BINDING, &after);
                require(GLuint(after) == samplers[i], "Sampler binding not restored");
                glBindSampler(i, 0);
            }
            glDeleteSamplers(2, samplers);
            glColorMask(1, 1, 1, 1);
            caller.end();
            glDisable(GL_SCISSOR_TEST);
            glDisable(GL_STENCIL_TEST);
            glDisable(GL_CULL_FACE);
            glDisable(GL_DEPTH_TEST);
            a.setStrength(-2);
            require(a.getStrength() == 0, "Strength lower clamp");
            a.setStrength(2);
            require(a.getStrength() == 1, "Strength upper clamp");
            GLuint sentinelTexture, sentinelRenderbuffer, capturePbo;
            glGenTextures(1, &sentinelTexture);
            glActiveTexture(GL_TEXTURE3);
            glBindTexture(GL_TEXTURE_2D, sentinelTexture);
            glGenRenderbuffers(1, &sentinelRenderbuffer);
            glBindRenderbuffer(GL_RENDERBUFFER, sentinelRenderbuffer);
            glGenBuffers(1, &capturePbo);
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, capturePbo);
            glBufferData(GL_PIXEL_UNPACK_BUFFER, 64, nullptr, GL_STATIC_DRAW);
            glClearColor(.2f, .3f, .4f, .5f);
            require(a.begin(13, 7), a.getLastError());
            GLfloat clearColour[4];
            glGetFloatv(GL_COLOR_CLEAR_VALUE, clearColour);
            require(std::abs(clearColour[0] - .2f) < 1e-6f &&
                        std::abs(clearColour[3] - .5f) < 1e-6f,
                    "Capture changed clear colour");
            ofClear(50, 100, 150, 127);
            require(a.end(), a.getLastError());
            require(a.getCapture().getWidth() == 13, "Capture size");
            glGetIntegerv(GL_ACTIVE_TEXTURE, &after);
            require(after == GL_TEXTURE3, "Capture active unit changed");
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &after);
            require(GLuint(after) == sentinelTexture, "Capture changed caller texture");
            glGetIntegerv(GL_RENDERBUFFER_BINDING, &after);
            require(GLuint(after) == sentinelRenderbuffer, "Capture changed caller renderbuffer");
            glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &after);
            require(GLuint(after) == capturePbo, "Capture changed caller PBO");
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
            glDeleteBuffers(1, &capturePbo);
            glBindRenderbuffer(GL_RENDERBUFFER, 0);
            glDeleteRenderbuffers(1, &sentinelRenderbuffer);
            glBindTexture(GL_TEXTURE_2D, 0);
            glDeleteTextures(1, &sentinelTexture);
            require(a.begin(9, 6), a.getLastError());
            require(a.end(), a.getLastError());
            require(a.getCapture().getWidth() == 9, "Capture resize");
            identityOutput.begin();
            require(a.draw(0, 0, w, h), a.getLastError());
            identityOutput.end();
            require(glGetError() == GL_NO_ERROR, "GL error after validation");
            ofLogNotice()
                << "PASS " << cases << " GPU reference cases; max RGB error=" << worst
                << " (tolerance 2/255), " << presetCases
                << " catalogue looks, alpha exact, feedback, resize, capture, state, instances";
        } catch (const std::exception &e) {
            ofLogError() << "FAIL GPU validation: " << e.what();
            status = 1;
        }
    }
    ofExit(status);
}
