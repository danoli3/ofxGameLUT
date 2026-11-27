#include "ofxGameLUTAtlas.h"
#include "ofxGameLUTData.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <set>
#include <sstream>
using namespace ofxGameLUTCPU;
static bool near(float a, float b) { return std::abs(a - b) < 2e-6f; }
int main() {
    assert(toHalf(0.f) == 0 && toHalf(-0.f) == 0x8000);
    assert(toHalf(1.f) == 0x3c00 && toHalf(-2.f) == 0xc000);
    assert(toHalf(65504.f) == 0x7bff);
    assert(toHalf(std::ldexp(1.f, -14)) == 0x0400);
    assert(toHalf(std::ldexp(1.f, -24)) == 1);
    assert(toHalf(std::ldexp(1.f, -25)) == 0);
    assert(toHalf(1.f + std::ldexp(1.f, -11)) == 0x3c00);
    assert(toHalf(1.f + 3 * std::ldexp(1.f, -11)) == 0x3c02);
    Data d;
    std::string e;
    for (auto n : {2u, 17u, 33u, 65u}) {
        assert(Data::generate(Preset::Identity, d, e, n));
        assert(d.validate(e));
        for (std::size_t b = 0; b < n; ++b)
            for (std::size_t g = 0; g < n; ++g)
                for (std::size_t r = 0; r < n; ++r) {
                    const auto &v = d.values[b * n * n + g * n + r];
                    assert(v[0] == float(r) / float(n - 1));
                    assert(v[1] == float(g) / float(n - 1));
                    assert(v[2] == float(b) / float(n - 1));
                }
        Atlas atlas;
        assert(makeAtlas(d, atlas, e, 4096));
        for (std::size_t b = 0; b < n; ++b)
            for (std::size_t g = 0; g < n; ++g)
                for (std::size_t r = 0; r < n; ++r) {
                    auto offset =
                        ((b / atlas.columns * n + g) * atlas.width + b % atlas.columns * n + r) * 4;
                    const auto &rgb = d.values[r + n * (g + n * b)];
                    for (int k = 0; k < 3; ++k)
                        assert(atlas.rgba[offset + k] == rgb[k]);
                    assert(atlas.rgba[offset + 3] == 1);
                }
        auto v = d.sample({{.123f, .789f, .345f}});
        assert(near(v[0], .123f) && near(v[1], .789f) && near(v[2], .345f));
    }
    const std::string entries = "0 0 0\n1 0 0\n0 1 0\n1 1 0\n0 0 1\n1 0 1\n0 1 1\n1 1 1\n";
    std::istringstream valid(" # comment\r\nTITLE \"a # title\" # trailing\nDOMAIN_MIN -1 0 "
                             "2\nDOMAIN_MAX 1 2 4\n\tLUT_3D_SIZE\t2\r\n" +
                             entries);
    assert(d.parse(valid, e));
    assert(d.title == "a # title");
    assert(d.values[1][0] == 1 && d.values[2][1] == 1 && d.values[4][2] == 1);
    auto v = d.sample({{0, 1, 3}});
    for (auto c : v)
        assert(near(c, .5f));
    v = d.sample({{-100, 100, 100}});
    assert(v[0] == 0 && v[1] == 1 && v[2] == 1);
    Data quoted;
    std::istringstream quotedInput(R"(TITLE "escaped \"# title" # comment
LUT_3D_SIZE 2
)" + entries);
    assert(quoted.parse(quotedInput, e));
    assert(quoted.title == R"(escaped "# title)");
    auto before = d.values;
    auto title = d.title;
    const std::string bad[] = {"",
                               "LUT_1D_SIZE 8\n",
                               "LUT_3D_SIZE 2\nLUT_1D_SIZE 2\n",
                               "LUT_3D_INPUT_RANGE 0 1\n",
                               "LUT_3D_SIZE -1\n",
                               "LUT_3D_SIZE 1\n",
                               "LUT_3D_SIZE 18446744073709551616\n",
                               "LUT_3D_SIZE 1000000\n",
                               "LUT_3D_SIZE 2\n0 0 0\n",
                               "LUT_3D_SIZE 2\n" + entries + "0 0 0\n",
                               "LUT_3D_SIZE 2\n0 nan 1\n",
                               "LUT_3D_SIZE 2\n0 1e100 1\n",
                               "LUT_3D_SIZE 2\n0 0 0 extra\n",
                               "LUT_3D_SIZE 2\nFOO 3\n",
                               "DOMAIN_MIN 1 0 0\nDOMAIN_MAX 1 1 1\nLUT_3D_SIZE 2\n" + entries,
                               "LUT_3D_SIZE 2\nLUT_3D_SIZE 2\n" + entries,
                               "TITLE bad\nLUT_3D_SIZE 2\n" + entries,
                               "LUT_3D_SIZE 2\n0 0 0\nDOMAIN_MAX 2 2 2\n",
                               std::string(17000, 'x')};
    for (const auto &text : bad) {
        std::istringstream in(text);
        assert(!d.parse(in, e));
        assert(!e.empty());
        assert(d.values == before && d.title == title);
    }
    Limits l;
    l.maxBytes = 7 * sizeof(RGB);
    std::istringstream tiny("LUT_3D_SIZE 2\n" + entries);
    assert(!d.parse(tiny, e, l));
    l = Limits{};
    l.maxFileBytes = 10;
    std::istringstream fileLimit("LUT_3D_SIZE 2\n" + entries);
    assert(!d.parse(fileLimit, e, l));
    l = Limits{};
    l.maxSize = std::numeric_limits<std::size_t>::max();
    l.maxBytes = std::numeric_limits<std::size_t>::max();
    std::istringstream overflow("LUT_3D_SIZE 4294967296\n");
    assert(!d.parse(overflow, e, l));
    assert(!d.loadCube("/does/not/exist.cube", e));
    assert(d.values == before);
    const auto &catalog = Data::presets();
    assert(catalog.size() == 40);
    assert(static_cast<int>(Preset::SocialWillow) == 29); // preserve existing saved preset IDs
    assert(static_cast<int>(Preset::UnderwaterBlue) == 30);
    std::set<std::string> names;
    std::set<std::vector<RGB>> uniqueLooks;
    for (const auto &info : catalog) {
        const auto i = static_cast<int>(info.preset);
        assert(names.insert(info.name).second);
        assert(Data::presetInfo(info.preset) == &info);
        assert(std::string(Data::presetName(info.preset)) == info.name);
        assert(info.recommendedStrength >= 0 && info.recommendedStrength <= 1);
        Data a, b;
        assert(Data::generate(static_cast<Preset>(i), a, e));
        assert(Data::generate(static_cast<Preset>(i), b, e));
        assert(a.values == b.values);
        assert(a.validate(e));
        for (const auto &rgb : a.values)
            for (float v : rgb)
                assert(v >= 0 && v <= 1);
        assert(uniqueLooks.insert(a.values).second);
        std::ostringstream out;
        assert(a.writeCube(out, e));
        std::istringstream in(out.str());
        assert(b.parse(in, e));
        assert(a.values == b.values);
    }
    assert(!Data::presetInfo(static_cast<Preset>(-1)));
    // Look intent on a neutral midtone: water hue and relative depth darkness.
    const auto water = [&](Preset p) {
        Data lut;
        assert(Data::generate(p, lut, e));
        assert(std::string(Data::presetInfo(p)->category) == "Underwater");
        assert(lut.values.front() == RGB({{0, 0, 0}}));
        return lut.sample({{.5f, .5f, .5f}});
    };
    const auto blue = water(Preset::UnderwaterBlue), green = water(Preset::UnderwaterGreen);
    const auto deep = water(Preset::UnderwaterDeepOcean), abyss = water(Preset::UnderwaterAbyss);
    const auto kelp = water(Preset::UnderwaterKelp), tropical = water(Preset::UnderwaterTropical);
    const auto luma = [](RGB c) { return .2126f * c[0] + .7152f * c[1] + .0722f * c[2]; };
    assert(blue[2] > blue[1] && blue[1] > blue[0]);
    assert(green[1] > green[2] && green[1] > green[0]);
    assert(kelp[1] > kelp[0] && kelp[0] > kelp[2]);
    assert(luma(abyss) < luma(deep) && luma(deep) < luma(blue));
    assert(luma(tropical) > luma(blue));
    Data reef;
    assert(Data::generate(Preset::UnderwaterReef, reef, e));
    assert(reef.sample({{1, 0, 0}})[0] > .95f); // warm coral remains warm
    assert(!Data::presetInfo(static_cast<Preset>(catalog.size())));
    Data preserved = d;
    assert(!Data::generate(static_cast<Preset>(catalog.size()), d, e));
    assert(d.values == preserved.values);
    // CSS Inkwell: brightness(1.25), contrast(.85), then luminance grayscale.
    Data inkwell;
    assert(Data::generate(Preset::SocialInkwell, inkwell, e));
    auto black = inkwell.sample({{0, 0, 0}}), white = inkwell.sample({{1, 1, 1}});
    for (int k = 0; k < 3; ++k) {
        assert(near(black[k], .075f));
        assert(near(white[k], .925f));
    }
    auto red = inkwell.sample({{1, 0, 0}});
    for (int k = 0; k < 3; ++k)
        assert(near(red[k], .25571f));
    Data extended;
    assert(Data::generate(Preset::Identity, extended, e, 2));
    extended.values[0] = {{-2, 3, 4}};
    std::ostringstream out;
    assert(extended.writeCube(out, e));
    Data copy;
    std::istringstream in(out.str());
    assert(copy.parse(in, e));
    assert(copy.values == extended.values);
    extended.values[0][0] = std::numeric_limits<float>::infinity();
    assert(!extended.validate(e));
    std::cout << "PASS: parser, ordering, domains, exact grid identity 2/17/33/65, malformed "
                 "input, limits, preservation, preset round trips\n";
}
