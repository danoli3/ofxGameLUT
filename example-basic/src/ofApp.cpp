#include "ofApp.h"
#include <cstdlib>
void ofApp::setup() {
    ofSetVerticalSync(true);
    demo.setup();
    ok = grade.setup();
    if (ok)
        ok = grade.setPreset(ofxGameLUT::Preset::SimulationGreen);
    grade.setStrength(.8f);
    windowResized(ofGetWidth(), ofGetHeight());
}
void ofApp::windowResized(int w, int h) {
    if (w < 1 || h < 1)
        return;
    ofFboSettings s;
    s.width = w;
    s.height = h;
    s.textureTarget = GL_TEXTURE_2D;
    s.internalformat = GL_RGBA8;
    s.useDepth = true;
    scene.allocate(s);
}
void ofApp::draw() {
    if (std::getenv("OFX_GAME_LUT_SMOKE") && ofGetFrameNum() > 5) {
        ofLogNotice() << "SMOKE rendered frames=" << ofGetFrameNum()
                      << " GL=" << glGetString(GL_VERSION);
        ofExit(ok ? 0 : 1);
    }
    if (ok && scene.isAllocated()) {
        scene.begin();
        demo.draw(scene.getWidth(), scene.getHeight());
        scene.end();
        grade.draw(scene.getTexture(), 0, 0, ofGetWidth(), ofGetHeight());
        if (split) {
            // Same source shown ungraded on the left. UI is drawn afterwards.
            ofPushStyle();
            ofSetColor(255);
            ofDisableAlphaBlending();
            scene.getTexture().drawSubsection(0, 0, ofGetWidth() / 2.f, ofGetHeight(), 0, 0,
                                              scene.getWidth() / 2, scene.getHeight());
            ofPopStyle();
        }
    }
    ofSetColor(255);
    ofDrawBitmapStringHighlight(
        grade.getLUT().title + "  " + ofToString(grade.getStrength() * 100, 0) + "%", 18, 24);
    if (!grade.getLastError().empty())
        ofDrawBitmapStringHighlight(grade.getLastError(), 18, 44);
}
void ofApp::keyPressed(int key) {
    if (key == '[' || key == ']') {
        const int count = static_cast<int>(ofxGameLUT::getPresets().size());
        preset = (preset + (key == ']' ? 1 : count - 1)) % count;
        grade.setPreset(ofxGameLUT::getPresets()[preset].preset);
    }
    if (key >= '1' && key <= '6') {
        preset = key - '1';
        grade.setPreset(static_cast<ofxGameLUT::Preset>(preset));
    }
    if (key == '+' || key == '=')
        grade.setStrength(grade.getStrength() + .05f);
    if (key == '-')
        grade.setStrength(grade.getStrength() - .05f);
    if (key == ' ')
        split = !split;
}

void ofApp::dragEvent(ofDragInfo info) {
    if (!info.files.empty())
        grade.loadCube(info.files.front());
}
