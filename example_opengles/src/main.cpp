#include "ofApp.h"
#ifndef TARGET_OF_IOS
int main() {
#ifdef TARGET_EMSCRIPTEN
    ofGLESWindowSettings settings;
    settings.setGLESVersion(OFX_GAME_LUT_ES_VERSION);
#else
    // Native desktop smoke/atlas validation. This does not claim an ES context.
    ofGLFWWindowSettings settings;
    settings.setGLVersion(3, 2);
#endif
    settings.setSize(1100, 720);
    ofCreateWindow(settings);
    ofRunApp(std::make_shared<ofApp>());
    ofRunMainLoop();
}
#endif
