#pragma once
#include "ofxGameLUT.h"
#include "DemoScene.h"
class ofApp : public ofBaseApp {
    ofxGameLUT left, right;
    ofFbo scene, processed;
    DemoScene demo;
    bool ok = false;

  public:
    void setup() override;
    void draw() override;
    void windowResized(int w, int h) override;
};
