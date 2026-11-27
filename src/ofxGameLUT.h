#pragma once
#include "ofMain.h"
#include "ofxGameLUTData.h"

// Display-referred sRGB RGB in/out. No implicit transfer/gamut conversion.
// Owns GL resources: use on the render thread; destroy/clear before context teardown.
class ofxGameLUT {
  public:
    using Preset = ofxGameLUTCPU::Preset;
    using PresetInfo = ofxGameLUTCPU::PresetInfo;
    static const std::vector<PresetInfo> &getPresets() { return ofxGameLUTCPU::Data::presets(); }
    enum class AlphaMode { Straight, Premultiplied };
    ofxGameLUT();
    ~ofxGameLUT();
    ofxGameLUT(const ofxGameLUT &) = delete;
    ofxGameLUT &operator=(const ofxGameLUT &) = delete;
    enum class Backend { Auto, Texture3D, Atlas2D };
    struct Settings {
        Backend backend = Backend::Auto;
        bool allow8BitFallback = false; // ES2 only: explicit permission to quantise [0,1] LUTs
    };
    bool setup();
    bool setup(const Settings &settings);
    Backend getBackend() const { return backend; }
    const char *getStorageFormat() const;
    bool isQuantized() const { return quantized; }
    void clear();
    bool setLUT(const ofxGameLUTCPU::Data &data);
    bool loadCube(const std::string &path); // relative to oF data directory
    bool setPreset(Preset preset, std::size_t size = 33);
    void setStrength(float value);
    float getStrength() const { return strength; }
    void setAlphaMode(AlphaMode mode) { alphaMode = mode; }
    const std::string &getLastError() const { return error; }
    const ofxGameLUTCPU::Data &getLUT() const { return data; }
    bool isReady() const { return ready && lutTexture != 0; }
    // Replaces pixels, preserving sampled alpha. Ignores oF colour tint/blend/depth.
    // Uses current oF model/view/projection; rectangle is always corner anchored.
    bool draw(const ofTexture &source, float x, float y, float width, float height);
    // Destination must already be allocated, single colour attachment, no MSAA.
    // No allocation/copy/readback; scales source to destination.
    bool process(const ofTexture &source, ofFbo &destination);
    // Optional internal capture, allocates only on size change. Pair only successful begin.
    bool begin(int width, int height);
    bool end();
    bool draw(float x, float y, float width, float height);
    const ofFbo &getCapture() const { return capture; }

  private:
    struct CaptureState;
    std::unique_ptr<CaptureState> captureState;
    struct Program {
        ofShader shader;
        GLint mvp = -1, extent = -1, flip = -1, bounds = -1, source = -1, lut = -1, domainMin = -1,
              domainSpan = -1, size = -1, strength = -1, premultiplied = -1, atlasSize = -1,
              atlasColumns = -1;
    } normalized, rectangle;
    bool buildProgram(Program &program, bool rect);
    bool fail(const std::string &message);
    bool feedback(GLuint texture) const;
    GLuint lutTexture = 0, vao = 0, vbo = 0;
    bool ready = false, capturing = false;
    bool modern = true, unpackSubImage = false, quantized = false;
    Backend backend = Backend::Auto;
    GLenum lutTarget = 0, lutInternalFormat = 0, lutUploadType = 0;
    int maxAttachments = 1, atlasWidth = 0, atlasHeight = 0, atlasColumns = 0;
    float strength = 1;
    AlphaMode alphaMode = AlphaMode::Straight;
    ofxGameLUTCPU::Data data;
    ofFbo capture;
    GLuint captureDepth = 0;
    std::string error;
};
