#include "ofApp.h"
#ifdef TARGET_OF_IOS
#include "ofxiOS.h"
int main() {
    ofiOSWindowSettings settings;
    settings.enableRetina = true;
    settings.enableDepth = true;
    settings.enableAntiAliasing = false;
    settings.enableHardwareOrientation = true;
#if OFX_GAME_LUT_ES_VERSION == 2
    settings.glesVersion = OFXIOS_RENDERER_ES2;
#else
    settings.glesVersion = OFXIOS_RENDERER_ES3;
#endif
    ofCreateWindow(settings);
    return ofRunApp(new ofApp);
}
#endif
