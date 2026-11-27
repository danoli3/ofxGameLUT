#include "ofApp.h"
#ifdef TARGET_EMSCRIPTEN
#include <emscripten.h>
#endif
int main() {
#ifdef TARGET_EMSCRIPTEN
    ofGLESWindowSettings settings;
    settings.setGLESVersion(3);
#else
    ofGLFWWindowSettings settings;
    settings.setGLVersion(3, 2);
#endif
    settings.setSize(1100, 720);
    ofCreateWindow(settings);
    ofRunApp(std::make_shared<ofApp>());
    ofRunMainLoop();
}
