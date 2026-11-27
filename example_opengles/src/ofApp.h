#pragma once
#include "DemoScene.h"
#include "ofxGameLUT.h"
#ifdef TARGET_OF_IOS
#include "ofxiOSApp.h"
using ExampleBase = ofxiOSApp;
#else
using ExampleBase = ofBaseApp;
#endif
#ifndef OFX_GAME_LUT_ES_VERSION
#define OFX_GAME_LUT_ES_VERSION 3
#endif
class ofApp : public ExampleBase {
  public:
    void setup() override;
    void update() override;
    void exit() override;
    void draw() override;
    void windowResized(int w, int h) override;
    void keyPressed(int key) override;
    void mousePressed(int x, int y, int button) override;
    void mouseDragged(int x, int y, int button) override;
#ifdef TARGET_OF_IOS
    void touchDown(ofTouchEventArgs &touch) override;
    void touchMoved(ofTouchEventArgs &touch) override;
#endif
  private:
    ofxGameLUT grade;
    ofFbo scene;
    GLuint sceneDepth = 0;
    DemoScene demo;
    int preset = 1;
    float split = .5f;
    bool ready = false;
    void nextPreset(int direction);
};
