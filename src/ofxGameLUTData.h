#pragma once
#include <array>
#include <cstddef>
#include <iosfwd>
#include <string>
#include <vector>

// GL-independent, display-referred RGB data. Red varies fastest.
namespace ofxGameLUTCPU {
using RGB = std::array<float, 3>;
enum class Preset {
    Identity,
    SimulationGreen,
    MachineBlue,
    LargeFormatNatural,
    LargeFormatEpic,
    PrintWarm,
    Social1977,
    SocialAden,
    SocialAmaro,
    SocialAshby,
    SocialBrannan,
    SocialBrooklyn,
    SocialCharmes,
    SocialClarendon,
    SocialCrema,
    SocialDogpatch,
    SocialGingham,
    SocialInkwell,
    SocialJuno,
    SocialLark,
    SocialLoFi,
    SocialLudwig,
    SocialMaven,
    SocialMoon,
    SocialReyes,
    SocialSkyline,
    SocialStinson,
    SocialValencia,
    SocialWalden,
    SocialWillow,
    UnderwaterBlue,
    UnderwaterGreen,
    UnderwaterDeepOcean,
    UnderwaterTropical,
    UnderwaterLagoon,
    UnderwaterKelp,
    UnderwaterArctic,
    UnderwaterAbyss,
    UnderwaterReef,
    UnderwaterNightDive
};
struct PresetInfo {
    Preset preset;
    const char *name;
    const char *category;
    const char *description;
    float recommendedStrength; // suggestion only; setPreset preserves the caller's strength
};
struct Limits {
    std::size_t maxSize = 129;
    std::size_t maxBytes = 64 * 1024 * 1024;
    std::size_t maxFileBytes = 128 * 1024 * 1024;
};
class Data {
  public:
    std::size_t size = 0;
    std::string title;
    RGB domainMin{{0, 0, 0}}, domainMax{{1, 1, 1}};
    std::vector<RGB> values;
    bool validate(std::string &error, const Limits &limits = {}) const;
    // Transactional: errors leave *this untouched; paths here are literal filesystem paths.
    bool parse(std::istream &input, std::string &error, const Limits &limits = {});
    bool loadCube(const std::string &path, std::string &error, const Limits &limits = {});
    bool writeCube(std::ostream &output, std::string &error) const;
    RGB sample(RGB input) const; // trilinear CPU reference; requires validated data
    static bool generate(Preset preset, Data &output, std::string &error, std::size_t size = 33,
                         const Limits &limits = {});
    static const std::vector<PresetInfo> &presets();
    static const PresetInfo *presetInfo(Preset preset);
    static const char *presetName(Preset preset);
};
} // namespace ofxGameLUTCPU
