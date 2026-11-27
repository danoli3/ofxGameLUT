#include "ofxGameLUTData.h"
#include <fstream>
#include <iostream>
#include <sstream>
static const char *notices = R"license(ofxGameLUT built-in LUT library

MIT License

Copyright (c) 2026 Dan Rosser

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

Social recipes adapted from Instagram.css
Source: https://github.com/picturepan2/instagram.css
Commit: b08f80f0578926e24ad195a26bdc0fc7f46749da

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
)license";

int main(int argc, char **argv) {
    if (argc < 2 || argc > 3) {
        std::cerr << "Usage: export-presets EXISTING_OUTPUT_DIRECTORY [CATEGORY]\n";
        return 2;
    }
    bool categoryFound = argc == 2;
    for (const auto &preset : ofxGameLUTCPU::Data::presets())
        categoryFound |= argc == 3 && std::string(preset.category) == argv[2];
    if (!categoryFound) {
        std::cerr << "Unknown category; use Utility, Cinematic, Social or Underwater\n";
        return 2;
    }
    std::ofstream manifest(std::string(argv[1]) + "/presets.tsv");
    if (!manifest) {
        std::cerr << "Cannot write output directory\n";
        return 1;
    }
    manifest << "name\tcategory\trecommended_strength\tdescription\n";
    for (const auto &preset : ofxGameLUTCPU::Data::presets()) {
        if (argc == 3 && std::string(preset.category) != argv[2])
            continue;
        auto p = preset.preset;
        ofxGameLUTCPU::Data d;
        std::string e;
        if (!ofxGameLUTCPU::Data::generate(p, d, e)) {
            std::cerr << e;
            return 1;
        }
        std::ofstream out(std::string(argv[1]) + "/" + d.title + ".cube");
        // Each cube carries its notice so copying one file keeps attribution.
        const std::string allNotices = notices;
        std::istringstream licence(
            std::string(preset.category) == "Social"
                ? allNotices
                : allNotices.substr(0, allNotices.find("Social recipes adapted")));
        std::string line;
        while (std::getline(licence, line))
            out << "# " << line << '\n';
        manifest << preset.name << '\t' << preset.category << '\t' << preset.recommendedStrength
                 << '\t' << preset.description << '\n';
        if (!d.writeCube(out, e)) {
            std::cerr << e;
            return 1;
        }
    }
    if (!manifest) {
        std::cerr << "Cannot write preset manifest\n";
        return 1;
    }
}
