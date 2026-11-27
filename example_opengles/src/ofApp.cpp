#include "ofApp.h"
#include <cstdlib>
#ifdef TARGET_EMSCRIPTEN
#include <emscripten/html5.h>
#endif
#ifdef OFX_GAME_LUT_VALIDATE
#include "Validation.h"
#endif
void ofApp::setup() {
#ifdef OFX_GAME_LUT_VALIDATE
    if (!validateGLES()) {
        ofExit(1);
        return;
    }
#endif
    demo.setup();
    ofxGameLUT::Settings settings;
    // A display example can accept the documented lower-precision last resort.
    // Library defaults still reject silent quantisation for imported float LUTs.
    settings.allow8BitFallback = true;
#ifndef TARGET_OPENGLES
    settings.backend = ofxGameLUT::Backend::Atlas2D;
#endif
    ready = grade.setup(settings);
    if (ready)
        ready = grade.setPreset(ofxGameLUT::Preset::SimulationGreen);
    grade.setStrength(.8f);
    windowResized(ofGetWidth(), ofGetHeight());
    ofLogNotice("example_opengles")
        << glGetString(GL_VERSION) << " / "
        << (grade.getBackend() == ofxGameLUT::Backend::Atlas2D ? "Atlas2D" : "Texture3D") << " / "
        << grade.getStorageFormat();
}
void ofApp::windowResized(int w, int h) {
    if (w < 1 || h < 1)
        return;
    if (scene.isAllocated() && scene.getWidth() == w && scene.getHeight() == h)
        return;
    ofFboSettings s;
    s.width = w;
    s.height = h;
    s.textureTarget = GL_TEXTURE_2D;
    s.internalformat = GL_RGBA;
    s.useDepth = false;
    s.depthStencilInternalFormat = GL_DEPTH_COMPONENT16;
    s.numSamples = 0;
    scene.allocate(s);
    // Portable depth16 without oF's legacy forced combined depth/stencil path.
    GLint fbo, renderbuffer;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fbo);
    glGetIntegerv(GL_RENDERBUFFER_BINDING, &renderbuffer);
    if (sceneDepth)
        glDeleteRenderbuffers(1, &sceneDepth);
    glGenRenderbuffers(1, &sceneDepth);
    glBindRenderbuffer(GL_RENDERBUFFER, sceneDepth);
    const auto &texture = scene.getTexture().getTextureData();
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, texture.tex_w, texture.tex_h);
    glBindFramebuffer(GL_FRAMEBUFFER, scene.getIdDrawBuffer());
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, sceneDepth);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        ready = false;
        ofLogError("example_opengles") << "Scene FBO incomplete";
    }
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glBindRenderbuffer(GL_RENDERBUFFER, renderbuffer);
}
void ofApp::update() {
#ifdef TARGET_EMSCRIPTEN
    double w = 0, h = 0;
    if (emscripten_get_element_css_size("#canvas", &w, &h) == EMSCRIPTEN_RESULT_SUCCESS && w >= 1 &&
        h >= 1 && (int(w) != ofGetWidth() || int(h) != ofGetHeight()))
        ofSetWindowShape(int(w), int(h));
#endif
}
void ofApp::exit() {
    grade.clear();
    scene.clear();
    if (sceneDepth)
        glDeleteRenderbuffers(1, &sceneDepth);
    sceneDepth = 0;
}
void ofApp::draw() {
    ofBackground(20);
    if (ready && scene.isAllocated()) {
        scene.begin();
        demo.draw(scene.getWidth(), scene.getHeight());
        scene.end();
        grade.draw(scene.getTexture(), 0, 0, ofGetWidth(), ofGetHeight());
        ofPushStyle();
        ofDisableAlphaBlending();
        ofSetColor(255);
        scene.getTexture().drawSubsection(0, 0, ofGetWidth() * split, ofGetHeight(), 0, 0,
                                          scene.getWidth() * split, scene.getHeight());
        ofSetColor(225);
        ofDrawLine(ofGetWidth() * split, 0, ofGetWidth() * split, ofGetHeight());
        ofPopStyle();
    }
    ofSetColor(255);
    ofDrawBitmapStringHighlight(grade.getLUT().title, 18, 24);
    if (grade.isQuantized())
        ofDrawBitmapStringHighlight("8-bit", 18, 44);
    if (!grade.getLastError().empty())
        ofDrawBitmapStringHighlight(grade.getLastError(), 18, 64);
    if (std::getenv("OFX_GAME_LUT_SMOKE") && ofGetFrameNum() > 5) {
        ofLogNotice() << "GLES EXAMPLE SMOKE PASS=" << (ready && grade.getLastError().empty());
        ofExit(ready && grade.getLastError().empty() ? 0 : 1);
    }
}
void ofApp::nextPreset(int direction) {
    const auto &presets = ofxGameLUT::getPresets();
    preset =
        (preset + direction + static_cast<int>(presets.size())) % static_cast<int>(presets.size());
    grade.setPreset(presets[preset].preset);
}
void ofApp::keyPressed(int key) {
    if (key == ']' || key == OF_KEY_RIGHT)
        nextPreset(1);
    if (key == '[' || key == OF_KEY_LEFT)
        nextPreset(-1);
    if (key == '+' || key == '=')
        grade.setStrength(grade.getStrength() + .01f);
    if (key == '-')
        grade.setStrength(grade.getStrength() - .01f);
}
void ofApp::mousePressed(int x, int y, int button) {
    if (button != 0)
        return;
    if (y < 60)
        nextPreset(1);
    else
        mouseDragged(x, y, button);
}
void ofApp::mouseDragged(int x, int, int button) {
    if (button == 0 && ofGetWidth() > 0)
        split = ofClamp(float(x) / ofGetWidth(), 0, 1);
}
#ifdef TARGET_OF_IOS
void ofApp::touchDown(ofTouchEventArgs &touch) { mousePressed(touch.x, touch.y, 0); }
void ofApp::touchMoved(ofTouchEventArgs &touch) { mouseDragged(touch.x, touch.y, 0); }
#endif
