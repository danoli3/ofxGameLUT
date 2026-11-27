#include "ofApp.h"
#include <cstdlib>
void ofApp::setup() {
    demo.setup();
    ok = left.setup() && right.setup();
    if (ok)
        ok = left.setPreset(ofxGameLUT::Preset::SimulationGreen) &&
             right.setPreset(ofxGameLUT::Preset::MachineBlue);
    windowResized(ofGetWidth(), ofGetHeight());
}
void ofApp::windowResized(int w, int h) {
    if (w < 2 || h < 1)
        return;
    ofFboSettings s;
    s.width = w / 2;
    s.height = h;
    s.textureTarget = GL_TEXTURE_2D;
    s.internalformat = GL_RGBA8;
    s.useDepth = true;
    scene.allocate(s);
    s.useDepth = false;
    processed.allocate(s);
}
void ofApp::draw() {
    if (std::getenv("OFX_GAME_LUT_SMOKE") && ofGetFrameNum() > 5) {
        ofLogNotice() << "SMOKE rendered frames=" << ofGetFrameNum()
                      << " GL=" << glGetString(GL_VERSION);
        ofExit(ok ? 0 : 1);
    }
    ofBackground(24);
    if (ok && scene.isAllocated()) {
        scene.begin();
        demo.draw(scene.getWidth(), scene.getHeight());
        scene.end();
        // One scene render. Direct pass for left; external-FBO pass for right.
        left.draw(scene.getTexture(), 0, 0, ofGetWidth() / 2.f, ofGetHeight());
        if (right.process(scene.getTexture(), processed)) {
            ofPushStyle();
            ofDisableAlphaBlending();
            ofSetColor(255);
            processed.draw(ofGetWidth() / 2.f, 0, ofGetWidth() / 2.f, ofGetHeight());
            ofPopStyle();
        }
    }
    ofSetColor(255);
    ofDrawBitmapStringHighlight("SimulationGreen", 18, 24);
    ofDrawBitmapStringHighlight("MachineBlue", ofGetWidth() / 2.f + 18, 24);
}
