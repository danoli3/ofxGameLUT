#include "ofxGameLUTData.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <utility>

namespace ofxGameLUTCPU {
namespace {
float clamp(float x) { return std::max(0.f, std::min(1.f, x)); }
bool countFor(std::size_t n, const Limits &l, std::size_t &count, std::string &e) {
    if (n < 2 || n > l.maxSize) {
        e = "LUT_3D_SIZE must be 2.." + std::to_string(l.maxSize);
        return false;
    }
    const auto max = std::numeric_limits<std::size_t>::max();
    if (n > max / n || n * n > max / n || n * n * n > l.maxBytes / sizeof(RGB)) {
        e = "LUT exceeds configured memory/overflow limit";
        return false;
    }
    count = n * n * n;
    if (count > std::vector<RGB>().max_size()) {
        e = "LUT exceeds container capacity";
        return false;
    }
    return true;
}
bool done(std::istringstream &s) {
    s >> std::ws;
    return s.eof();
}
// Colour recipes adapted from instagram.css, MIT, Copyright (c) 2017 Yan Zhu.
// Commit b08f80f0578926e24ad195a26bdc0fc7f46749da; see THIRD_PARTY_NOTICES.md.
// Only uniform overlays/colour operations: no vignette or spatial effects.
enum class Filter { End, Sepia, Hue, Saturate, Brightness, Contrast, Grayscale };
enum class Blend { None, Multiply, Overlay, Lighten, Darken, SoftLight };
struct Operation {
    Filter type = Filter::End;
    float value = 0;
};
struct SocialRecipe {
    Blend blend;
    RGB overlay;
    float opacity;
    std::array<Operation, 6> operations;
};
const SocialRecipe socialRecipes[] = {
    {Blend::None,
     {{0, 0, 0}},
     0,
     {{{Filter::Sepia, .5f}, {Filter::Hue, -30.f}, {Filter::Saturate, 1.4f}}}}, // 1977
    {Blend::Multiply,
     {{125.f / 255.f, 105.f / 255.f, 24.f / 255.f}},
     .1f,
     {{{Filter::Sepia, .2f}, {Filter::Brightness, 1.15f}, {Filter::Saturate, 1.4f}}}}, // aden
    {Blend::Overlay,
     {{125.f / 255.f, 105.f / 255.f, 24.f / 255.f}},
     .2f,
     {{{Filter::Sepia, .35f},
       {Filter::Contrast, 1.1f},
       {Filter::Brightness, 1.2f},
       {Filter::Saturate, 1.3f}}}}, // amaro
    {Blend::Lighten,
     {{125.f / 255.f, 105.f / 255.f, 24.f / 255.f}},
     .35f,
     {{{Filter::Sepia, .5f}, {Filter::Contrast, 1.2f}, {Filter::Saturate, 1.8f}}}}, // ashby
    {Blend::None,
     {{0, 0, 0}},
     0,
     {{{Filter::Sepia, .4f},
       {Filter::Contrast, 1.25f},
       {Filter::Brightness, 1.1f},
       {Filter::Saturate, .9f},
       {Filter::Hue, -2.f}}}}, // brannan
    {Blend::Overlay,
     {{127.f / 255.f, 187.f / 255.f, 227.f / 255.f}},
     .2f,
     {{{Filter::Sepia, .25f},
       {Filter::Contrast, 1.25f},
       {Filter::Brightness, 1.25f},
       {Filter::Hue, 5.f}}}}, // brooklyn
    {Blend::Darken,
     {{125.f / 255.f, 105.f / 255.f, 24.f / 255.f}},
     .25f,
     {{{Filter::Sepia, .25f},
       {Filter::Contrast, 1.25f},
       {Filter::Brightness, 1.25f},
       {Filter::Saturate, 1.35f},
       {Filter::Hue, -5.f}}}}, // charmes
    {Blend::Overlay,
     {{127.f / 255.f, 187.f / 255.f, 227.f / 255.f}},
     .4f,
     {{{Filter::Sepia, .15f},
       {Filter::Contrast, 1.25f},
       {Filter::Brightness, 1.25f},
       {Filter::Hue, 5.f}}}}, // clarendon
    {Blend::Multiply,
     {{125.f / 255.f, 105.f / 255.f, 24.f / 255.f}},
     .2f,
     {{{Filter::Sepia, .5f},
       {Filter::Contrast, 1.25f},
       {Filter::Brightness, 1.15f},
       {Filter::Saturate, .9f},
       {Filter::Hue, -2.f}}}}, // crema
    {Blend::None,
     {{0, 0, 0}},
     0,
     {{{Filter::Sepia, .35f}, {Filter::Saturate, 1.1f}, {Filter::Contrast, 1.5f}}}}, // dogpatch
    {Blend::SoftLight,
     {{230.f / 255.f, 230.f / 255.f, 230.f / 255.f}},
     1.f,
     {{{Filter::Contrast, 1.1f}, {Filter::Brightness, 1.1f}}}}, // gingham
    {Blend::None,
     {{0, 0, 0}},
     0,
     {{{Filter::Brightness, 1.25f},
       {Filter::Contrast, .85f},
       {Filter::Grayscale, 1.f}}}}, // inkwell
    {Blend::Overlay,
     {{127.f / 255.f, 187.f / 255.f, 227.f / 255.f}},
     .2f,
     {{{Filter::Sepia, .35f},
       {Filter::Contrast, 1.15f},
       {Filter::Brightness, 1.15f},
       {Filter::Saturate, 1.8f}}}}, // juno
    {Blend::None,
     {{0, 0, 0}},
     0,
     {{{Filter::Sepia, .25f},
       {Filter::Contrast, 1.2f},
       {Filter::Brightness, 1.3f},
       {Filter::Saturate, 1.25f}}}},                                                       // lark
    {Blend::None, {{0, 0, 0}}, 0, {{{Filter::Saturate, 1.1f}, {Filter::Contrast, 1.5f}}}}, // lofi
    {Blend::Overlay,
     {{125.f / 255.f, 105.f / 255.f, 24.f / 255.f}},
     .1f,
     {{{Filter::Sepia, .25f},
       {Filter::Contrast, 1.05f},
       {Filter::Brightness, 1.05f},
       {Filter::Saturate, 2.f}}}}, // ludwig
    {Blend::Darken,
     {{158.f / 255.f, 175.f / 255.f, 30.f / 255.f}},
     .25f,
     {{{Filter::Sepia, .35f},
       {Filter::Contrast, 1.05f},
       {Filter::Brightness, 1.05f},
       {Filter::Saturate, 1.75f}}}}, // maven
    {Blend::None,
     {{0, 0, 0}},
     0,
     {{{Filter::Brightness, 1.4f},
       {Filter::Contrast, .95f},
       {Filter::Saturate, 0.f},
       {Filter::Sepia, .35f}}}}, // moon
    {Blend::None,
     {{0, 0, 0}},
     0,
     {{{Filter::Sepia, .75f},
       {Filter::Contrast, .75f},
       {Filter::Brightness, 1.25f},
       {Filter::Saturate, 1.4f}}}}, // reyes
    {Blend::None,
     {{0, 0, 0}},
     0,
     {{{Filter::Sepia, .15f},
       {Filter::Contrast, 1.25f},
       {Filter::Brightness, 1.25f},
       {Filter::Saturate, 1.2f}}}}, // skyline
    {Blend::Lighten,
     {{125.f / 255.f, 105.f / 255.f, 24.f / 255.f}},
     .45f,
     {{{Filter::Sepia, .35f},
       {Filter::Contrast, 1.25f},
       {Filter::Brightness, 1.1f},
       {Filter::Saturate, 1.25f}}}}, // stinson
    {Blend::Lighten,
     {{230.f / 255.f, 193.f / 255.f, 61.f / 255.f}},
     .1f,
     {{{Filter::Sepia, .25f}, {Filter::Contrast, 1.1f}, {Filter::Brightness, 1.1f}}}}, // valencia
    {Blend::Darken,
     {{229.f / 255.f, 240.f / 255.f, 128.f / 255.f}},
     .5f,
     {{{Filter::Sepia, .35f},
       {Filter::Contrast, .8f},
       {Filter::Brightness, 1.25f},
       {Filter::Saturate, 1.4f}}}}, // walden
    {Blend::None,
     {{0, 0, 0}},
     0,
     {{{Filter::Brightness, 1.2f},
       {Filter::Contrast, .85f},
       {Filter::Saturate, .05f},
       {Filter::Sepia, .2f}}}}, // willow
};
RGB applySocial(RGB c, std::size_t index) {
    const auto &recipe = socialRecipes[index];
    for (int k = 0; k < 3; ++k) {
        const float base = c[k], blend = recipe.overlay[k];
        float mixed = base;
        switch (recipe.blend) {
        case Blend::None:
            break;
        case Blend::Multiply:
            mixed = base * blend;
            break;
        case Blend::Overlay:
            mixed = base <= .5f ? 2 * base * blend : 1 - 2 * (1 - base) * (1 - blend);
            break;
        case Blend::Lighten:
            mixed = std::max(base, blend);
            break;
        case Blend::Darken:
            mixed = std::min(base, blend);
            break;
        case Blend::SoftLight: {
            const float d = base <= .25f ? ((16 * base - 12) * base + 4) * base : std::sqrt(base);
            mixed = blend <= .5f ? base - (1 - 2 * blend) * base * (1 - base)
                                 : base + (2 * blend - 1) * (d - base);
            break;
        }
        }
        c[k] = base + recipe.opacity * (mixed - base);
    }
    for (const auto &op : recipe.operations) {
        const RGB input = c;
        const float a = op.value;
        switch (op.type) {
        case Filter::End:
            return c;
        case Filter::Brightness:
            for (auto &v : c)
                v *= a;
            break;
        case Filter::Contrast:
            for (auto &v : c)
                v = a * (v - .5f) + .5f;
            break;
        case Filter::Grayscale: {
            const float gray = .2126f * c[0] + .7152f * c[1] + .0722f * c[2];
            for (int k = 0; k < 3; ++k)
                c[k] = input[k] + a * (gray - input[k]);
            break;
        }
        case Filter::Saturate: {
            const float gray = .213f * c[0] + .715f * c[1] + .072f * c[2];
            for (int k = 0; k < 3; ++k)
                c[k] = gray + a * (input[k] - gray);
            break;
        }
        case Filter::Sepia: {
            const RGB sepia{{.393f * c[0] + .769f * c[1] + .189f * c[2],
                             .349f * c[0] + .686f * c[1] + .168f * c[2],
                             .272f * c[0] + .534f * c[1] + .131f * c[2]}};
            for (int k = 0; k < 3; ++k)
                c[k] = input[k] + a * (sepia[k] - input[k]);
            break;
        }
        case Filter::Hue: {
            const float angle = a * 3.14159265358979323846f / 180.f;
            const float co = std::cos(angle), si = std::sin(angle);
            c = {{(.213f + .787f * co - .213f * si) * input[0] +
                      (.715f - .715f * co - .715f * si) * input[1] +
                      (.072f - .072f * co + .928f * si) * input[2],
                  (.213f - .213f * co + .143f * si) * input[0] +
                      (.715f + .285f * co + .140f * si) * input[1] +
                      (.072f - .072f * co - .283f * si) * input[2],
                  (.213f - .213f * co - .787f * si) * input[0] +
                      (.715f - .715f * co + .715f * si) * input[1] +
                      (.072f + .928f * co + .072f * si) * input[2]}};
            break;
        }
        }
        for (auto &v : c)
            v = clamp(v);
    }
    return c;
}
// Original creative sRGB code-value transforms, not depth/absorption models or
// corrective camera profiles. Index order matches the appended Underwater enums.
struct WaterRecipe {
    float saturation, contrast, brightness;
    RGB gain, shadow, highlight;
    float warmProtection;
};
const WaterRecipe waterRecipes[] = {
    //                 s     k     e        RGB gain           shadow tint          highlight tint
    //                 warm
    {.90f,
     .18f,
     .98f,
     {{.78f, 1.f, 1.06f}},
     {{-.035f, .015f, .065f}},
     {{-.005f, .025f, .035f}},
     .12f}, // blue
    {.78f,
     .12f,
     .94f,
     {{.76f, 1.04f, .86f}},
     {{-.035f, .070f, .015f}},
     {{.005f, .030f, -.015f}},
     .08f}, // green
    {.66f,
     .34f,
     .68f,
     {{.40f, .70f, 1.f}},
     {{-.040f, .015f, .090f}},
     {{-.025f, .010f, .055f}},
     0.f}, // deep ocean
    {1.12f,
     .10f,
     1.06f,
     {{.88f, 1.03f, 1.05f}},
     {{-.020f, .040f, .050f}},
     {{.025f, .030f, .005f}},
     .45f}, // tropical
    {.96f,
     -.12f,
     1.05f,
     {{.80f, 1.05f, .98f}},
     {{-.015f, .045f, .035f}},
     {{.015f, .045f, .015f}},
     .20f}, // lagoon
    {.72f,
     .30f,
     .84f,
     {{.80f, 1.02f, .69f}},
     {{-.020f, .065f, -.005f}},
     {{.025f, .030f, -.025f}},
     .15f}, // kelp
    {.48f,
     -.18f,
     1.04f,
     {{.90f, 1.01f, 1.06f}},
     {{.005f, .030f, .060f}},
     {{.010f, .020f, .030f}},
     .05f}, // arctic
    {.42f,
     .45f,
     .42f,
     {{.30f, .58f, .95f}},
     {{-.020f, .005f, .065f}},
     {{-.015f, .005f, .045f}},
     0.f}, // abyss
    {1.16f,
     .20f,
     1.02f,
     {{.94f, 1.f, 1.03f}},
     {{-.030f, .015f, .060f}},
     {{.045f, .020f, -.005f}},
     .65f}, // reef
    {.60f,
     .38f,
     .55f,
     {{.48f, .95f, .89f}},
     {{-.025f, .060f, .050f}},
     {{.010f, .045f, .020f}},
     .12f}, // night dive
};
RGB applyWater(RGB c, std::size_t index) {
    const auto &recipe = waterRecipes[index];
    const RGB input = c;
    const float y = .2126f * c[0] + .7152f * c[1] + .0722f * c[2];
    // A continuous red-dominance mask retains warm coral/subject colours in
    // selected looks, while neutral water receives the full colour treatment.
    const float warm = recipe.warmProtection * clamp(2.f * (c[0] - std::max(c[1], c[2])));
    for (int k = 0; k < 3; ++k) {
        float v = clamp(y + recipe.saturation * (input[k] - y));
        v += recipe.contrast * v * (1 - v) * (2 * v - 1);
        v *= recipe.brightness * recipe.gain[k];
        v += 4 * y * (1 - y) * ((1 - y) * recipe.shadow[k] + y * recipe.highlight[k]);
        c[k] = clamp(v * (1 - warm) + input[k] * warm);
    }
    return c;
}
RGB transform(RGB c, Preset p) {
    if (p == Preset::Identity)
        return c;
    const int waterIndex = static_cast<int>(p) - static_cast<int>(Preset::UnderwaterBlue);
    if (waterIndex >= 0 &&
        waterIndex < static_cast<int>(sizeof(waterRecipes) / sizeof(waterRecipes[0])))
        return applyWater(c, static_cast<std::size_t>(waterIndex));
    const int socialIndex = static_cast<int>(p) - static_cast<int>(Preset::Social1977);
    if (socialIndex >= 0 &&
        socialIndex < static_cast<int>(sizeof(socialRecipes) / sizeof(socialRecipes[0])))
        return applySocial(c, static_cast<std::size_t>(socialIndex));
    const float y = .2126f * c[0] + .7152f * c[1] + .0722f * c[2];
    float saturation = 1, contrast = 0;
    RGB shadow{{0, 0, 0}}, light{{0, 0, 0}};
    switch (p) {
    case Preset::SimulationGreen:
        saturation = .82f;
        contrast = .24f;
        shadow = {{-.025f, .065f, -.012f}};
        light = {{.015f, .018f, -.025f}};
        break;
    case Preset::MachineBlue:
        saturation = .57f;
        contrast = .17f;
        shadow = {{-.035f, .005f, .055f}};
        light = {{-.018f, .008f, .025f}};
        break;
    case Preset::LargeFormatNatural:
        saturation = .94f;
        contrast = -.12f;
        break;
    case Preset::LargeFormatEpic:
        saturation = 1.06f;
        contrast = .32f;
        shadow = {{-.025f, .008f, .035f}};
        light = {{.035f, .012f, -.025f}};
        break;
    case Preset::PrintWarm:
        saturation = .90f;
        contrast = .20f;
        shadow = {{.016f, -.006f, -.025f}};
        light = {{.035f, .012f, -.035f}};
        break;
    default:
        break;
    }
    for (int k = 0; k < 3; ++k) {
        float v = clamp(y + saturation * (c[k] - y));
        v += contrast * v * (1 - v) * (2 * v - 1);
        // Tint vanishes at black and white; smoothly separates shadow/highlight hue.
        v += 4 * y * (1 - y) * ((1 - y) * shadow[k] + y * light[k]);
        c[k] = clamp(v);
    }
    return c;
}
} // namespace
bool Data::validate(std::string &e, const Limits &l) const {
    e.clear();
    std::size_t count;
    if (!countFor(size, l, count, e))
        return false;
    if (values.size() != count) {
        e = "Expected " + std::to_string(count) + " RGB entries, got " +
            std::to_string(values.size());
        return false;
    }
    for (int k = 0; k < 3; ++k)
        if (!std::isfinite(domainMin[k]) || !std::isfinite(domainMax[k]) ||
            !(domainMax[k] > domainMin[k]) || !std::isfinite(domainMax[k] - domainMin[k])) {
            e = "DOMAIN_MAX must exceed finite DOMAIN_MIN on every channel, with finite span";
            return false;
        }
    for (const auto &rgb : values)
        for (float v : rgb)
            if (!std::isfinite(v)) {
                e = "Non-finite LUT entry";
                return false;
            }
    return true;
}
bool Data::parse(std::istream &in, std::string &e, const Limits &limits) {
    Data next;
    e.clear();
    std::size_t bytes = 0, lineNo = 0, count = 0;
    bool sizeSeen = false, minSeen = false, maxSeen = false, titleSeen = false, dataSeen = false;
    auto fail = [&](const std::string &why) {
        e = "Line " + std::to_string(lineNo) + ": " + why;
        return false;
    };
    try {
        while (true) {
            std::string line;
            char ch;
            while (in.get(ch)) {
                if (++bytes > limits.maxFileBytes)
                    return fail("File exceeds configured byte limit");
                if (ch == '\n')
                    break;
                if (line.size() >= 16384)
                    return fail("Line exceeds 16 KiB limit");
                line += ch;
            }
            if (line.empty() && !in)
                break;
            ++lineNo;
            // A # inside a quoted TITLE is not a comment.
            bool quoted = false, escaped = false;
            for (std::size_t i = 0; i < line.size(); ++i) {
                if (escaped) {
                    escaped = false;
                    continue;
                }
                if (quoted && line[i] == '\\') {
                    escaped = true;
                    continue;
                }
                if (line[i] == '"')
                    quoted = !quoted;
                if (line[i] == '#' && !quoted) {
                    line.resize(i);
                    break;
                }
            }
            std::istringstream s(line);
            s.imbue(std::locale::classic());
            std::string key;
            if (!(s >> key))
                continue;
            if (key == "LUT_1D_SIZE" || key == "LUT_1D_INPUT_RANGE" || key == "LUT_3D_INPUT_RANGE")
                return fail("1D/shaper and INPUT_RANGE extensions unsupported; export a standalone "
                            "DOMAIN_MIN/MAX 3D .cube");
            if (key == "TITLE") {
                if (titleSeen || dataSeen)
                    return fail("Duplicate or misplaced TITLE");
                s >> std::ws;
                if (s.peek() != '"' || !(s >> std::quoted(next.title)) || !done(s))
                    return fail("TITLE requires one quoted string");
                titleSeen = true;
            } else if (key == "LUT_3D_SIZE") {
                std::string n;
                if (sizeSeen || dataSeen || !(s >> n) || !done(s) ||
                    n.find_first_not_of("0123456789") != std::string::npos)
                    return fail("Invalid/duplicate LUT_3D_SIZE");
                // Checked decimal accumulation also works when a WebAssembly
                // application disables C++ exception catching.
                for (char digit : n) {
                    const auto value = static_cast<std::size_t>(digit - '0');
                    if (next.size > (std::numeric_limits<std::size_t>::max() - value) / 10)
                        return fail("Size overflow");
                    next.size = next.size * 10 + value;
                }
                if (!countFor(next.size, limits, count, e))
                    return fail(e);
                sizeSeen = true;
            } else if (key == "DOMAIN_MIN" || key == "DOMAIN_MAX") {
                bool &seen = key == "DOMAIN_MIN" ? minSeen : maxSeen;
                auto &rgb = key == "DOMAIN_MIN" ? next.domainMin : next.domainMax;
                if (seen || dataSeen || !(s >> rgb[0] >> rgb[1] >> rgb[2]) || !done(s))
                    return fail("Invalid/duplicate/misplaced domain");
                seen = true;
            } else {
                if (!sizeSeen)
                    return fail("Expected LUT_3D_SIZE before RGB data");
                // Validate the domain before allocating the entries.
                for (int k = 0; k < 3; ++k)
                    if (!std::isfinite(next.domainMin[k]) || !std::isfinite(next.domainMax[k]) ||
                        !(next.domainMax[k] > next.domainMin[k]) ||
                        !std::isfinite(next.domainMax[k] - next.domainMin[k]))
                        return fail("Invalid domain bounds");
                if (!dataSeen)
                    next.values.reserve(count);
                dataSeen = true;
                std::istringstream rgbStream(line);
                rgbStream.imbue(std::locale::classic());
                RGB rgb;
                if (!(rgbStream >> rgb[0] >> rgb[1] >> rgb[2]) || !done(rgbStream))
                    return fail(
                        "Expected exactly three finite RGB floats (or unsupported directive)");
                for (float v : rgb)
                    if (!std::isfinite(v))
                        return fail("Non-finite RGB entry");
                if (next.values.size() == count)
                    return fail("Too many RGB entries");
                next.values.push_back(rgb);
            }
        }
        if (in.bad())
            return fail("Input read failed");
        if (!next.validate(e, limits))
            return fail(e);
        *this = std::move(next);
        return true;
    } catch (const std::bad_alloc &) {
        return fail("LUT allocation failed");
    }
}
bool Data::loadCube(const std::string &path, std::string &e, const Limits &l) {
    std::ifstream in(path);
    if (!in) {
        e = "Cannot open .cube: " + path;
        return false;
    }
    return parse(in, e, l);
}
bool Data::writeCube(std::ostream &out, std::string &e) const {
    if (!validate(e))
        return false;
    // Build locally so the caller's locale/precision are unchanged.
    std::ostringstream s;
    s.imbue(std::locale::classic());
    s << std::setprecision(std::numeric_limits<float>::max_digits10);
    std::string clean = title;
    for (char &c : clean)
        if (c == '\n' || c == '\r' || c == '"' || c == '\\')
            c = ' ';
    s << "TITLE \"" << clean << "\"\nLUT_3D_SIZE " << size << '\n';
    for (int i = 0; i < 2; ++i) {
        const auto &d = i ? domainMax : domainMin;
        s << (i ? "DOMAIN_MAX " : "DOMAIN_MIN ") << d[0] << ' ' << d[1] << ' ' << d[2] << '\n';
    }
    for (const auto &v : values)
        s << v[0] << ' ' << v[1] << ' ' << v[2] << '\n';
    out << s.str();
    if (!out) {
        e = "Cannot write .cube";
        return false;
    }
    return true;
}
RGB Data::sample(RGB c) const {
    std::size_t lo[3], hi[3];
    float t[3];
    for (int k = 0; k < 3; ++k) {
        float p = clamp((c[k] - domainMin[k]) / (domainMax[k] - domainMin[k])) * float(size - 1);
        lo[k] = static_cast<std::size_t>(p);
        hi[k] = std::min(lo[k] + 1, size - 1);
        t[k] = p - float(lo[k]);
    }
    RGB result{{0, 0, 0}};
    for (int b = 0; b < 2; ++b)
        for (int g = 0; g < 2; ++g)
            for (int r = 0; r < 2; ++r) {
                const auto &v = values[(b ? hi[2] : lo[2]) * size * size +
                                       (g ? hi[1] : lo[1]) * size + (r ? hi[0] : lo[0])];
                float w = (r ? t[0] : 1 - t[0]) * (g ? t[1] : 1 - t[1]) * (b ? t[2] : 1 - t[2]);
                for (int k = 0; k < 3; ++k)
                    result[k] += w * v[k];
            }
    return result;
}
const std::vector<PresetInfo> &Data::presets() {
    static const std::vector<PresetInfo> catalog = {
        {Preset::Identity, "Identity", "Utility", "Unchanged RGB", 1.f},
        {Preset::SimulationGreen, "SimulationGreen", "Cinematic",
         "Green shadows and restrained blues", .8f},
        {Preset::MachineBlue, "MachineBlue", "Cinematic", "Cold desaturated blue steel", .8f},
        {Preset::LargeFormatNatural, "LargeFormatNatural", "Cinematic", "Restrained natural colour",
         1.f},
        {Preset::LargeFormatEpic, "LargeFormatEpic", "Cinematic", "Warm/cool cinematic contrast",
         .8f},
        {Preset::PrintWarm, "PrintWarm", "Cinematic", "Warm print-inspired colour", .8f},
        {Preset::Social1977, "Social1977", "Social", "Warm magenta vintage colour", .75f},
        {Preset::SocialAden, "SocialAden", "Social", "Soft warm pastel", .75f},
        {Preset::SocialAmaro, "SocialAmaro", "Social", "Bright golden lift", .75f},
        {Preset::SocialAshby, "SocialAshby", "Social", "Warm muted highlights", .75f},
        {Preset::SocialBrannan, "SocialBrannan", "Social", "Warm high-contrast print", .75f},
        {Preset::SocialBrooklyn, "SocialBrooklyn", "Social", "Cool bright contrast", .75f},
        {Preset::SocialCharmes, "SocialCharmes", "Social", "Rich warm colour", .75f},
        {Preset::SocialClarendon, "SocialClarendon", "Social", "Cool punchy contrast", .75f},
        {Preset::SocialCrema, "SocialCrema", "Social", "Creamy warm neutrals", .75f},
        {Preset::SocialDogpatch, "SocialDogpatch", "Social", "Deep sepia contrast", .75f},
        {Preset::SocialGingham, "SocialGingham", "Social", "Soft lifted monochrome tint", .75f},
        {Preset::SocialInkwell, "SocialInkwell", "Social", "Clean soft black and white", .75f},
        {Preset::SocialJuno, "SocialJuno", "Social", "Vivid warm colour with cool separation",
         .75f},
        {Preset::SocialLark, "SocialLark", "Social", "Bright warm colour", .75f},
        {Preset::SocialLoFi, "SocialLoFi", "Social", "Deep blacks and stronger colour", .75f},
        {Preset::SocialLudwig, "SocialLudwig", "Social", "Warm intense colour", .75f},
        {Preset::SocialMaven, "SocialMaven", "Social", "Warm yellow-green colour", .75f},
        {Preset::SocialMoon, "SocialMoon", "Social", "Warm monochrome", .75f},
        {Preset::SocialReyes, "SocialReyes", "Social", "Faded warm pastel", .75f},
        {Preset::SocialSkyline, "SocialSkyline", "Social", "Bright warm saturation", .75f},
        {Preset::SocialStinson, "SocialStinson", "Social", "Soft warm lifted tones", .75f},
        {Preset::SocialValencia, "SocialValencia", "Social", "Gentle warm highlights", .75f},
        {Preset::SocialWalden, "SocialWalden", "Social", "Faded warm yellow colour", .75f},
        {Preset::SocialWillow, "SocialWillow", "Social", "Soft near-monochrome sepia", .75f},
        {Preset::UnderwaterBlue, "UnderwaterBlue", "Underwater",
         "Clear ocean blue with cyan highlights", .75f},
        {Preset::UnderwaterGreen, "UnderwaterGreen", "Underwater", "Cool green coastal water",
         .70f},
        {Preset::UnderwaterDeepOcean, "UnderwaterDeepOcean", "Underwater",
         "Dark cobalt water with restrained reds", .85f},
        {Preset::UnderwaterTropical, "UnderwaterTropical", "Underwater",
         "Bright turquoise with warm subject colour", .70f},
        {Preset::UnderwaterLagoon, "UnderwaterLagoon", "Underwater",
         "Soft luminous mint and aquamarine", .75f},
        {Preset::UnderwaterKelp, "UnderwaterKelp", "Underwater", "Dark olive-green kelp forest",
         .80f},
        {Preset::UnderwaterArctic, "UnderwaterArctic", "Underwater",
         "Pale icy blue with low saturation", .75f},
        {Preset::UnderwaterAbyss, "UnderwaterAbyss", "Underwater",
         "Very dark desaturated midnight blue", .90f},
        {Preset::UnderwaterReef, "UnderwaterReef", "Underwater",
         "Vivid blue water with protected coral warmth", .70f},
        {Preset::UnderwaterNightDive, "UnderwaterNightDive", "Underwater",
         "Dark cyan-green night-dive mood", .85f},
    };
    return catalog;
}
const PresetInfo *Data::presetInfo(Preset p) {
    const auto &catalog = presets();
    const auto index = static_cast<int>(p);
    if (index < 0 || static_cast<std::size_t>(index) >= catalog.size())
        return nullptr;
    return &catalog[static_cast<std::size_t>(index)];
}
const char *Data::presetName(Preset p) {
    const auto info = presetInfo(p);
    return info ? info->name : "Unknown";
}
bool Data::generate(Preset p, Data &output, std::string &e, std::size_t n, const Limits &l) {
    e.clear();
    std::size_t count;
    if (!countFor(n, l, count, e))
        return false;
    if (!presetInfo(p)) {
        e = "Unknown preset";
        return false;
    }
    try {
        Data d;
        d.size = n;
        d.title = presetName(p);
        d.values.reserve(count);
        for (std::size_t b = 0; b < n; ++b)
            for (std::size_t g = 0; g < n; ++g)
                for (std::size_t r = 0; r < n; ++r)
                    d.values.push_back(
                        transform(RGB{{float(r) / float(n - 1), float(g) / float(n - 1),
                                       float(b) / float(n - 1)}},
                                  p));
        output = std::move(d);
        return true;
    } catch (const std::bad_alloc &) {
        e = "Preset allocation failed";
        return false;
    }
}
} // namespace ofxGameLUTCPU
