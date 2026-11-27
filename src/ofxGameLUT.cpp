#include "ofxGameLUT.h"
#include "ofxGameLUTAtlas.h"
#include "ofxGameLUTShaders.h"
#ifdef TARGET_EMSCRIPTEN
#include <emscripten/html5.h>
#endif
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <utility>

namespace {
constexpr GLenum texture3D = 0x806F, binding3D = 0x806A, halfFloatOES = 0x8D61;
#if !defined(TARGET_OPENGLES) || defined(TARGET_OPENGLES_3)
#define OFX_GAME_LUT_MODERN_GL
#endif
void bindVao(bool modern, GLuint vao) {
#ifdef OFX_GAME_LUT_MODERN_GL
    if (modern) {
        glBindVertexArray(vao);
        return;
    }
#endif
#ifdef TARGET_OPENGLES
    glBindVertexArrayOES(vao);
#endif
}
void createVao(bool modern, GLuint &vao) {
#ifdef OFX_GAME_LUT_MODERN_GL
    if (modern) {
        glGenVertexArrays(1, &vao);
        return;
    }
#endif
#ifdef TARGET_OPENGLES
    glGenVertexArraysOES(1, &vao);
#endif
}
void deleteVao(bool modern, GLuint &vao) {
#ifdef OFX_GAME_LUT_MODERN_GL
    if (modern) {
        glDeleteVertexArrays(1, &vao);
        return;
    }
#endif
#ifdef TARGET_OPENGLES
    glDeleteVertexArraysOES(1, &vao);
#endif
}
bool hasExtension(const std::string &extensions, const char *name) {
    return (" " + extensions + " ").find(" " + std::string(name) + " ") != std::string::npos;
}
bool srgbFormat(GLenum format) { return format >= 0x8C40 && format <= 0x8C43; }
// ES2 uses OES VAOs to avoid modifying the caller's vertex attribute pointers.
struct State {
    GLint active = 0, program = 0, vao = 0, buffer = 0, tex0 = 0, tex1 = 0, sampler0 = 0,
          sampler1 = 0;
    bool surface, modern, armed = true;
    GLenum lutTarget;
    GLint drawFramebuffer = 0, readFramebuffer = 0, renderbuffer = 0, viewport[4]{};
#ifndef TARGET_OPENGLES
    GLint rect0 = 0;
    GLboolean srgb = false;
#endif
    GLboolean blend = false, depth = false, cull = false, scissor = false, stencil = false,
              raster = false, mask[4]{};
    State(bool surface, bool modern, GLenum target)
        : surface(surface), modern(modern), lutTarget(target) {
        capture();
    }
    void capture() {
        armed = true;
        if (surface) {
#ifdef OFX_GAME_LUT_MODERN_GL
            if (modern) {
                glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &drawFramebuffer);
                glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &readFramebuffer);
            } else
#endif
                glGetIntegerv(GL_FRAMEBUFFER_BINDING, &drawFramebuffer);
            glGetIntegerv(GL_VIEWPORT, viewport);
            glGetIntegerv(GL_RENDERBUFFER_BINDING, &renderbuffer);
        }
        glGetIntegerv(GL_ACTIVE_TEXTURE, &active);
        glGetIntegerv(GL_CURRENT_PROGRAM, &program);
        glGetIntegerv(0x85B5, &vao); // GL_VERTEX_ARRAY_BINDING / _OES
        glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &buffer);
        glActiveTexture(GL_TEXTURE0);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &tex0);
#ifndef TARGET_OPENGLES
        glGetIntegerv(GL_TEXTURE_BINDING_RECTANGLE, &rect0);
        srgb = glIsEnabled(GL_FRAMEBUFFER_SRGB);
#endif
#ifdef OFX_GAME_LUT_MODERN_GL
        if (modern)
            glGetIntegerv(GL_SAMPLER_BINDING, &sampler0);
#endif
        glActiveTexture(GL_TEXTURE1);
        glGetIntegerv(lutTarget == GL_TEXTURE_2D ? GL_TEXTURE_BINDING_2D : binding3D, &tex1);
#ifdef OFX_GAME_LUT_MODERN_GL
        if (modern) {
            glGetIntegerv(GL_SAMPLER_BINDING, &sampler1);
            raster = glIsEnabled(GL_RASTERIZER_DISCARD);
        }
#endif
        blend = glIsEnabled(GL_BLEND);
        depth = glIsEnabled(GL_DEPTH_TEST);
        cull = glIsEnabled(GL_CULL_FACE);
        scissor = glIsEnabled(GL_SCISSOR_TEST);
        stencil = glIsEnabled(GL_STENCIL_TEST);
        glGetBooleanv(GL_COLOR_WRITEMASK, mask);
        glActiveTexture(active);
    }
    ~State() { restore(); }
    void restore() {
        if (!armed)
            return;
        armed = false;
        if (surface) {
#ifdef OFX_GAME_LUT_MODERN_GL
            if (modern) {
                glBindFramebuffer(GL_DRAW_FRAMEBUFFER, drawFramebuffer);
                glBindFramebuffer(GL_READ_FRAMEBUFFER, readFramebuffer);
            } else
#endif
                glBindFramebuffer(GL_FRAMEBUFFER, drawFramebuffer);
            glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
            glBindRenderbuffer(GL_RENDERBUFFER, renderbuffer);
        }
        glUseProgram(program);
        bindVao(modern, vao);
        glBindBuffer(GL_ARRAY_BUFFER, buffer);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex0);
#ifndef TARGET_OPENGLES
        glBindTexture(GL_TEXTURE_RECTANGLE, rect0);
        toggle(GL_FRAMEBUFFER_SRGB, srgb);
#endif
#ifdef OFX_GAME_LUT_MODERN_GL
        if (modern)
            glBindSampler(0, sampler0);
#endif
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(lutTarget, tex1);
#ifdef OFX_GAME_LUT_MODERN_GL
        if (modern) {
            glBindSampler(1, sampler1);
            toggle(GL_RASTERIZER_DISCARD, raster);
        }
#endif
        glActiveTexture(active);
        toggle(GL_BLEND, blend);
        toggle(GL_DEPTH_TEST, depth);
        toggle(GL_CULL_FACE, cull);
        toggle(GL_SCISSOR_TEST, scissor);
        toggle(GL_STENCIL_TEST, stencil);
        glColorMask(mask[0], mask[1], mask[2], mask[3]);
    }
    static void toggle(GLenum cap, GLboolean value) {
        if (value)
            glEnable(cap);
        else
            glDisable(cap);
    }
};
struct UnpackState {
    bool modern, subImage;
    GLint alignment = 0, rowLength = 0, skipPixels = 0, skipRows = 0, imageHeight = 0,
          skipImages = 0, buffer = 0;
#ifndef TARGET_OPENGLES
    GLint swapBytes = 0;
#endif
    UnpackState(bool modern, bool subImage) : modern(modern), subImage(subImage) {
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &alignment);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        if (modern || subImage) {
            glGetIntegerv(0x0CF2, &rowLength);
            glGetIntegerv(0x0CF3, &skipRows);
            glGetIntegerv(0x0CF4, &skipPixels);
            glPixelStorei(0x0CF2, 0);
            glPixelStorei(0x0CF3, 0);
            glPixelStorei(0x0CF4, 0);
        }
#ifdef OFX_GAME_LUT_MODERN_GL
        if (modern) {
            glGetIntegerv(GL_UNPACK_IMAGE_HEIGHT, &imageHeight);
            glGetIntegerv(GL_UNPACK_SKIP_IMAGES, &skipImages);
            glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &buffer);
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
            glPixelStorei(GL_UNPACK_IMAGE_HEIGHT, 0);
            glPixelStorei(GL_UNPACK_SKIP_IMAGES, 0);
        }
#endif
#ifndef TARGET_OPENGLES
        glGetIntegerv(GL_UNPACK_SWAP_BYTES, &swapBytes);
        glPixelStorei(GL_UNPACK_SWAP_BYTES, GL_FALSE);
#endif
    }
    ~UnpackState() {
        glPixelStorei(GL_UNPACK_ALIGNMENT, alignment);
        if (modern || subImage) {
            glPixelStorei(0x0CF2, rowLength);
            glPixelStorei(0x0CF3, skipRows);
            glPixelStorei(0x0CF4, skipPixels);
        }
#ifdef OFX_GAME_LUT_MODERN_GL
        if (modern) {
            glPixelStorei(GL_UNPACK_IMAGE_HEIGHT, imageHeight);
            glPixelStorei(GL_UNPACK_SKIP_IMAGES, skipImages);
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, buffer);
        }
#endif
#ifndef TARGET_OPENGLES
        glPixelStorei(GL_UNPACK_SWAP_BYTES, swapBytes);
#endif
    }
};
} // namespace
struct ofxGameLUT::CaptureState : State {
    CaptureState(bool modern, GLenum target) : State(true, modern, target) {}
};
ofxGameLUT::ofxGameLUT() = default;
ofxGameLUT::~ofxGameLUT() { clear(); }
bool ofxGameLUT::fail(const std::string &message) {
    error = message;
    ofLogError("ofxGameLUT") << message;
    return false;
}
void ofxGameLUT::clear() {
    if (capturing)
        end();
    if (lutTexture)
        glDeleteTextures(1, &lutTexture);
    if (vbo)
        glDeleteBuffers(1, &vbo);
    if (vao)
        deleteVao(modern, vao);
    captureState.reset();
    lutTexture = vao = vbo = 0;
    ready = false;
    normalized.shader.unload();
    rectangle.shader.unload();
    capture.clear();
    if (captureDepth)
        glDeleteRenderbuffers(1, &captureDepth);
    captureDepth = 0;
}
bool ofxGameLUT::buildProgram(Program &p, bool rect) {
#ifdef TARGET_OPENGLES
    const bool es = true;
#else
    const bool es = false;
#endif
    const auto sources = ofxGameLUTShaders::make(es, !modern, backend == Backend::Atlas2D, rect);
    if (!p.shader.setupShaderFromSource(GL_VERTEX_SHADER, sources.vertex) ||
        !p.shader.setupShaderFromSource(GL_FRAGMENT_SHADER, sources.fragment))
        return false;
    glBindAttribLocation(p.shader.getProgram(), 0, "position");
    if (!p.shader.linkProgram())
        return false;
    auto loc = [&](const char *n) { return glGetUniformLocation(p.shader.getProgram(), n); };
    p.atlasSize = loc("atlasSize");
    p.atlasColumns = loc("atlasColumns");
    p.mvp = loc("mvp");
    p.bounds = loc("bounds");
    p.extent = loc("extent");
    p.flip = loc("flip");
    p.source = loc("sourceTex");
    p.lut = loc("lutTex");
    p.domainMin = loc("domainMin");
    p.domainSpan = loc("domainSpan");
    p.size = loc("lutSize");
    p.strength = loc("strength");
    p.premultiplied = loc("premultiplied");
    return true;
}
bool ofxGameLUT::setup() { return setup(Settings{}); }
const char *ofxGameLUT::getStorageFormat() const {
    if (!ready)
        return "Unallocated";
    if (quantized)
        return "RGBA8";
    return lutUploadType == GL_FLOAT && !modern ? "RGBA32F" : "16F";
}
bool ofxGameLUT::setup(const Settings &settings) {
    if (ready) {
        error.clear();
        return true;
    }
    const auto version = glGetString(GL_VERSION);
    if (!version || !ofIsGLProgrammableRenderer())
        return fail("A current programmable GL 3.2 / OpenGL ES 2 or 3 context is required");
    const std::string text(reinterpret_cast<const char *>(version));
    const auto digit = text.find_first_of("0123456789");
    int major = 0, minor = 0;
    if (digit == std::string::npos ||
        std::sscanf(text.c_str() + digit, "%d.%d", &major, &minor) != 2)
        return fail("Cannot identify GL version: " + text);
    if (text.find("WebGL") == 0)
        ++major; // WebGL 1/2 correspond to ES 2/3.
    std::string extensions;
#ifdef TARGET_OPENGLES
    if (major < 2)
        return fail("OpenGL ES 2 / WebGL 1 or newer required");
    modern = major >= 3;
#ifndef OFX_GAME_LUT_MODERN_GL
    if (modern)
        return fail("ES3 context requires building without TARGET_FORCE_GLES_2");
#endif
    if (!modern) {
#ifdef TARGET_EMSCRIPTEN
        const auto context = emscripten_webgl_get_current_context();
        // Enable WebGL extensions before using their GL entry points/formats.
        if (!emscripten_webgl_enable_extension(context, "OES_vertex_array_object"))
            return fail("WebGL1 requires OES_vertex_array_object; try WebGL2");
        for (const char *ext :
             {"OES_texture_half_float", "OES_texture_half_float_linear", "OES_texture_float",
              "OES_texture_float_linear", "WEBGL_draw_buffers"})
            emscripten_webgl_enable_extension(context, ext);
#endif
        const auto ext = glGetString(GL_EXTENSIONS);
        if (ext)
            extensions = reinterpret_cast<const char *>(ext);
        if (!hasExtension(extensions, "GL_OES_vertex_array_object") &&
            !hasExtension(extensions, "OES_vertex_array_object"))
            return fail("ES2 needs OES_vertex_array_object to preserve caller vertex state; use "
                        "ES3/WebGL2 or a compatible GPU");
        GLint range[2], precision = 0;
        glGetShaderPrecisionFormat(GL_FRAGMENT_SHADER, GL_HIGH_FLOAT, range, &precision);
        if (!precision)
            return fail("ES2 fragment highp required for accurate LUT sampling; use ES3/WebGL2");
    }
#else
    modern = true;
    if (major < 3 || (major == 3 && minor < 2))
        return fail("Desktop OpenGL 3.2 core required");
    GLint profile = 0;
    glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
    if (!(profile & GL_CONTEXT_CORE_PROFILE_BIT))
        return fail("Desktop core profile required");
#endif
    backend = settings.backend == Backend::Auto ? (modern ? Backend::Texture3D : Backend::Atlas2D)
                                                : settings.backend;
    if (backend != Backend::Texture3D && backend != Backend::Atlas2D)
        return fail("Unknown LUT backend");
    if (!modern && backend == Backend::Texture3D)
        return fail("ES2/WebGL1 has no core sampler3D; select Atlas2D or Auto");
    lutTarget = backend == Backend::Atlas2D ? GL_TEXTURE_2D : texture3D;
    quantized = false;
    lutUploadType = GL_FLOAT;
#ifdef OFX_GAME_LUT_MODERN_GL
    if (modern)
        lutInternalFormat = backend == Backend::Atlas2D ? GL_RGBA16F : GL_RGB16F;
    else
#endif
    {
        lutInternalFormat = GL_RGBA;
        const auto supported = [&](const char *name) {
            return hasExtension(extensions, name) ||
                   hasExtension(extensions, ("GL_" + std::string(name)).c_str());
        };
        if (supported("OES_texture_half_float") && supported("OES_texture_half_float_linear"))
            lutUploadType = halfFloatOES;
        else if (supported("OES_texture_float") && supported("OES_texture_float_linear"))
            lutUploadType = GL_FLOAT;
        else if (settings.allow8BitFallback) {
            quantized = true;
            lutUploadType = GL_UNSIGNED_BYTE;
            ofLogWarning("ofxGameLUT") << "Using explicitly enabled 8-bit LUT fallback";
        } else
            return fail("ES2 needs filterable half/float textures; enable allow8BitFallback "
                        "explicitly, or use ES3/WebGL2");
    }
    unpackSubImage = hasExtension(extensions, "GL_EXT_unpack_subimage");
    maxAttachments = 1;
#ifdef OFX_GAME_LUT_MODERN_GL
    if (modern)
        glGetIntegerv(GL_MAX_COLOR_ATTACHMENTS, &maxAttachments);
    else
#endif
        if (hasExtension(extensions, "GL_EXT_draw_buffers") ||
            hasExtension(extensions, "GL_WEBGL_draw_buffers") ||
            hasExtension(extensions, "WEBGL_draw_buffers"))
        glGetIntegerv(0x8CDF, &maxAttachments);
    State state(false, modern, lutTarget);
    if (!buildProgram(normalized, false))
        return fail("Cannot compile/link LUT shader; see shader log");
#ifndef TARGET_OPENGLES
    if (!buildProgram(rectangle, true))
        return fail("Cannot compile/link rectangle LUT shader");
#endif
    const GLfloat corners[] = {0, 0, 1, 0, 0, 1, 1, 1};
    createVao(modern, vao);
    bindVao(modern, vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(corners), corners, GL_STATIC_DRAW);
#ifdef TARGET_EMSCRIPTEN
    // oF's emulated client attributes are global, not VAO-local. Native WebGL
    // preserves those emulated attributes and protects our private VAO from
    // Emscripten's pre-draw client-array uploads.
    EM_ASM({
        const gl = GL.currentContext.GLctx;
        gl.enableVertexAttribArray(0);
        gl.vertexAttribPointer(0, 2, gl.FLOAT, false, 0, 0);
    });
#else
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
#endif
    ready = true;
    if (!setPreset(Preset::Identity)) {
        clear();
        return false;
    }
    error.clear();
    return true;
}
bool ofxGameLUT::setLUT(const ofxGameLUTCPU::Data &input) {
    if (!ready)
        return fail("Call setup() with a supported current context before uploading a LUT");
    std::string why;
    if (!input.validate(why))
        return fail(why);
    for (int k = 0; k < 3; ++k) {
        if (input.domainMax[k] - input.domainMin[k] < std::numeric_limits<float>::min())
            return fail(
                "GPU domain span must be a normal positive float; rescale the LUT input domain");
    }
    GLint maxSize = 0;
    ofxGameLUTCPU::Atlas atlas;
    if (backend == Backend::Texture3D) {
#ifdef OFX_GAME_LUT_MODERN_GL
        glGetIntegerv(GL_MAX_3D_TEXTURE_SIZE, &maxSize);
#endif
        if (input.size > static_cast<std::size_t>(maxSize))
            return fail("LUT exceeds GL_MAX_3D_TEXTURE_SIZE=" + std::to_string(maxSize));
    } else {
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
        if (!ofxGameLUTCPU::makeAtlas(input, atlas, why, maxSize))
            return fail(why);
    }
    for (const auto &rgb : input.values)
        for (float v : rgb) {
            if (quantized && (v < 0 || v > 1))
                return fail("RGBA8 LUT fallback requires values in [0,1]; floating-point storage "
                            "is needed for this LUT");
            if (!quantized && (modern || lutUploadType == halfFloatOES) && std::abs(v) > 65504.f)
                return fail("LUT exceeds half-float range (+/-65504); rescale before import");
        }
    // CPU copy and GL candidate both succeed before replacing the working LUT.
    ofxGameLUTCPU::Data next;
    try {
        next = input;
    } catch (const std::bad_alloc &) {
        return fail("Cannot allocate CPU LUT copy");
    }
    State state(false, modern, lutTarget);
    UnpackState unpack(modern, unpackSubImage);
    // Don't attribute a caller's pending GL error to the upload.
    if (glGetError() != GL_NO_ERROR)
        return fail("Pending GL error before upload; clear caller errors and retry");
    GLuint candidate = 0;
    glGenTextures(1, &candidate);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(lutTarget, candidate);
    glTexParameteri(lutTarget, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(lutTarget, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(lutTarget, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(lutTarget, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (backend == Backend::Texture3D) {
#ifdef OFX_GAME_LUT_MODERN_GL
        glTexParameteri(lutTarget, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
        glTexImage3D(lutTarget, 0, lutInternalFormat, static_cast<GLsizei>(input.size),
                     static_cast<GLsizei>(input.size), static_cast<GLsizei>(input.size), 0, GL_RGB,
                     GL_FLOAT, input.values.data());
#endif
    } else {
        const void *pixels = atlas.rgba.data();
        std::vector<std::uint16_t> half;
        std::vector<unsigned char> bytes;
        try {
            if (lutUploadType == halfFloatOES) {
                half.reserve(atlas.rgba.size());
                for (float v : atlas.rgba)
                    half.push_back(ofxGameLUTCPU::toHalf(v));
                pixels = half.data();
            } else if (quantized) {
                bytes.reserve(atlas.rgba.size());
                for (float v : atlas.rgba)
                    bytes.push_back(static_cast<unsigned char>(std::lround(v * 255)));
                pixels = bytes.data();
            }
        } catch (const std::bad_alloc &) {
            glDeleteTextures(1, &candidate);
            return fail("Cannot allocate LUT upload buffer");
        }
        glTexImage2D(lutTarget, 0, lutInternalFormat, static_cast<GLsizei>(atlas.width),
                     static_cast<GLsizei>(atlas.height), 0, GL_RGBA, lutUploadType, pixels);
    }
    GLenum status = glGetError();
    if (!candidate || status != GL_NO_ERROR) {
        if (candidate)
            glDeleteTextures(1, &candidate);
        return fail("LUT upload failed, GL error=" + std::to_string(status));
    }
    if (lutTexture)
        glDeleteTextures(1, &lutTexture);
    lutTexture = candidate;
    atlasWidth = static_cast<int>(atlas.width);
    atlasHeight = static_cast<int>(atlas.height);
    atlasColumns = static_cast<int>(atlas.columns);
    data = std::move(next);
    error.clear();
    return true;
}
bool ofxGameLUT::loadCube(const std::string &path) {
    ofxGameLUTCPU::Data next;
    std::string why;
    if (!next.loadCube(ofToDataPath(path, true), why))
        return fail(why);
    return setLUT(next);
}
bool ofxGameLUT::setPreset(Preset p, std::size_t n) {
    ofxGameLUTCPU::Data next;
    std::string why;
    if (!ofxGameLUTCPU::Data::generate(p, next, why, n))
        return fail(why);
    return setLUT(next);
}
void ofxGameLUT::setStrength(float v) {
    strength = std::isfinite(v) ? std::max(0.f, std::min(1.f, v)) : 0.f;
}
bool ofxGameLUT::feedback(GLuint id) const {
    GLenum target = GL_FRAMEBUFFER;
    GLint framebuffer = 0;
#ifdef OFX_GAME_LUT_MODERN_GL
    if (modern) {
        target = GL_DRAW_FRAMEBUFFER;
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &framebuffer);
    } else
#endif
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &framebuffer);
    if (!framebuffer)
        return false;
    for (GLint i = 0; i < maxAttachments + 2; ++i) {
        GLenum attachment = i < maxAttachments ? GL_COLOR_ATTACHMENT0 + i
                                               : (i == maxAttachments ? GL_DEPTH_ATTACHMENT
                                                                      : GL_STENCIL_ATTACHMENT);
        GLint type = 0, name = 0;
        glGetFramebufferAttachmentParameteriv(target, attachment,
                                              GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE, &type);
        if (type == GL_TEXTURE) {
            glGetFramebufferAttachmentParameteriv(target, attachment,
                                                  GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME, &name);
            if (static_cast<GLuint>(name) == id)
                return true;
        }
    }
    return false;
}
bool ofxGameLUT::draw(const ofTexture &source, float x, float y, float w, float h) {
    if (!isReady())
        return fail("No working LUT; call setup() first");
    if (!source.isAllocated() || source.getWidth() <= 0 || source.getHeight() <= 0 ||
        !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(w) || !std::isfinite(h) ||
        w <= 0 || h <= 0)
        return fail("Source must be allocated and draw dimensions finite and positive");
    const auto &t = source.getTextureData();
    Program *p = &normalized;
    if (srgbFormat(t.glInternalFormat))
        return fail("sRGB texture formats auto-decode; provide display-referred RGB in a non-sRGB "
                    "texture format");
    if (t.textureTarget != GL_TEXTURE_2D) {
#ifndef TARGET_OPENGLES
        if (t.textureTarget == GL_TEXTURE_RECTANGLE)
            p = &rectangle;
        else
#endif
            return fail("Source target must be GL_TEXTURE_2D (or rectangle on desktop)");
    }
    if (feedback(t.textureID))
        return fail("Source texture is attached to current draw FBO: feedback loop rejected");
    State state(false, modern, lutTarget);
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_STENCIL_TEST);
#ifdef OFX_GAME_LUT_MODERN_GL
    if (modern)
        glDisable(GL_RASTERIZER_DISCARD);
#endif
#ifndef TARGET_OPENGLES
    glDisable(GL_FRAMEBUFFER_SRGB);
#endif
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glUseProgram(p->shader.getProgram());
    const auto renderer = ofGetCurrentRenderer();
    const glm::mat4 matrix = renderer->getCurrentMatrix(OF_MATRIX_PROJECTION) *
                             renderer->getCurrentMatrix(OF_MATRIX_MODELVIEW);
    glUniformMatrix4fv(p->mvp, 1, GL_FALSE, &matrix[0][0]);
    glUniform4f(p->bounds, x, y, w, h);
    glUniform2f(p->extent, t.tex_t, t.tex_u);
    glUniform1i(p->flip, t.bFlipTexture == ofIsVFlipped() ? 1 : 0);
    glUniform3fv(p->domainMin, 1, data.domainMin.data());
    glUniform3f(p->domainSpan, data.domainMax[0] - data.domainMin[0],
                data.domainMax[1] - data.domainMin[1], data.domainMax[2] - data.domainMin[2]);
    glUniform1f(p->size, static_cast<float>(data.size));
    glUniform1f(p->strength, strength);
    glUniform1i(p->premultiplied, alphaMode == AlphaMode::Premultiplied ? 1 : 0);
    glActiveTexture(GL_TEXTURE0);
#ifdef OFX_GAME_LUT_MODERN_GL
    if (modern)
        glBindSampler(0, 0);
#endif
    glBindTexture(t.textureTarget, t.textureID);
    glUniform1i(p->source, 0);
    glActiveTexture(GL_TEXTURE1);
#ifdef OFX_GAME_LUT_MODERN_GL
    if (modern)
        glBindSampler(1, 0);
#endif
    glBindTexture(lutTarget, lutTexture);
    glUniform1i(p->lut, 1);
    glUniform2f(p->atlasSize, float(atlasWidth), float(atlasHeight));
    glUniform1f(p->atlasColumns, float(atlasColumns));
    bindVao(modern, vao);
#ifdef TARGET_EMSCRIPTEN
    EM_ASM({ GL.currentContext.GLctx.drawArrays(5 /* TRIANGLE_STRIP */, 0, 4); });
#else
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
#endif
    error.clear();
    return true;
}
bool ofxGameLUT::process(const ofTexture &source, ofFbo &destination) {
    if (!isReady() || !destination.isAllocated() || destination.getNumTextures() != 1 ||
        destination.getId() != destination.getIdDrawBuffer())
        return fail(
            "process requires setup and an allocated single-colour, non-MSAA destination FBO");
    const auto format = destination.getTexture().getTextureData().glInternalFormat;
    if (srgbFormat(format))
        return fail("Destination must use non-sRGB storage to avoid implicit encoding");
    if (source.isAllocated() &&
        source.getTextureData().textureID == destination.getTexture().getTextureData().textureID)
        return fail("Source/destination feedback loop rejected");
    // ofFbo manages renderer view/style/framebuffer stacks. Preserve raw state too.
    State state(true, modern, lutTarget);
    destination.begin();
    ofPushMatrix();
    ofSetupScreenOrtho(destination.getWidth(), destination.getHeight());
    bool ok = draw(source, 0, 0, destination.getWidth(), destination.getHeight());
    ofPopMatrix();
    destination.end();
    return ok;
}
bool ofxGameLUT::begin(int w, int h) {
    if (!isReady() || capturing || w <= 0 || h <= 0)
        return fail("begin requires setup, positive size, and no active capture");
    GLint maxSize = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
    if (w > maxSize || h > maxSize)
        return fail("Capture exceeds GL_MAX_TEXTURE_SIZE");
    if (!captureState)
        captureState = std::make_unique<CaptureState>(modern, lutTarget);
    else
        captureState->capture();
    if (!capture.isAllocated() || capture.getWidth() != w || capture.getHeight() != h) {
        ofFboSettings s;
        s.width = w;
        s.height = h;
        s.textureTarget = GL_TEXTURE_2D;
        s.internalformat = GL_RGBA;
#ifdef OFX_GAME_LUT_MODERN_GL
        if (modern)
            s.internalformat = GL_RGBA8;
#endif
        s.depthStencilInternalFormat = GL_DEPTH_COMPONENT16;
        s.useDepth = modern;
        s.numSamples = 0;
        {
            // oF allocation binds on the active unit and may use pixel-unpack
            // state. Isolate it on a saved unit, including a caller's PBO.
            State allocationState(true, modern, lutTarget);
            UnpackState unpack(modern, unpackSubImage);
            glActiveTexture(GL_TEXTURE0);
            capture.allocate(s);
            if (captureDepth)
                glDeleteRenderbuffers(1, &captureDepth);
            captureDepth = 0;
            if (!modern && capture.isAllocated()) {
                // Some oF ES2 versions force a combined depth/stencil format.
                // Attach portable depth16, matching the actual colour storage
                // (which oF may pad to powers of two), not the logical view size.
                glGenRenderbuffers(1, &captureDepth);
                glBindRenderbuffer(GL_RENDERBUFFER, captureDepth);
                const auto &texture = capture.getTexture().getTextureData();
                glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, texture.tex_w,
                                      texture.tex_h);
                glBindFramebuffer(GL_FRAMEBUFFER, capture.getIdDrawBuffer());
                glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER,
                                          captureDepth);
                const auto status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
                if (status != GL_FRAMEBUFFER_COMPLETE) {
                    ofLogError("ofxGameLUT")
                        << "ES2 capture depth status=" << status << " GL error=" << glGetError();
                    capture.clear();
                    glDeleteRenderbuffers(1, &captureDepth);
                    captureDepth = 0;
                }
            }
        }
        if (!capture.isAllocated()) {
            captureState->restore();
            return fail("Capture FBO allocation failed");
        }
    }
    capture.begin();
    GLfloat clearColour[4];
    glGetFloatv(GL_COLOR_CLEAR_VALUE, clearColour);
    GLboolean colourMask[4], depthMask;
    glGetBooleanv(GL_COLOR_WRITEMASK, colourMask);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &depthMask);
    const auto scissor = glIsEnabled(GL_SCISSOR_TEST);
    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    ofClear(0, 0, 0, 0);
    glClearColor(clearColour[0], clearColour[1], clearColour[2], clearColour[3]);
    glColorMask(colourMask[0], colourMask[1], colourMask[2], colourMask[3]);
    glDepthMask(depthMask);
    State::toggle(GL_SCISSOR_TEST, scissor);

    capturing = true;
    error.clear();
    return true;
}
bool ofxGameLUT::end() {
    if (!capturing)
        return fail("end without successful begin");
    capture.end();
    captureState->restore();
    capturing = false;
    error.clear();
    return true;
}
bool ofxGameLUT::draw(float x, float y, float w, float h) {
    if (capturing || !capture.isAllocated())
        return fail("Complete a capture before drawing it");
    return draw(capture.getTexture(), x, y, w, h);
}
