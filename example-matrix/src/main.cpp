#include "ofApp.h"
int main(int argc, char **argv) {
    ofGLFWWindowSettings settings;
    settings.setGLVersion(3, 2);
    settings.setHiDPI(true);
    settings.setSize(1420, 940);
    auto window = std::dynamic_pointer_cast<ofAppGLFWWindow>(ofCreateWindow(settings));
    // oF's GLFW window size API uses physical pixels. Keep the original
    // 1420x940 point window size when the backing framebuffer is Retina.
    const int scale = window->getPixelScreenCoordScale();
    window->setWindowShape(1420 * scale, 940 * scale);
    auto app = std::make_shared<ofApp>();
    if (argc > 1)
        app->initialPath = argv[1];
    ofRunApp(app);
    ofRunMainLoop();
}
