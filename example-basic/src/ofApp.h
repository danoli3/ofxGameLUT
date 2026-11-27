#pragma once
#include "ofxGameLUT.h"
#include "DemoScene.h"
class ofApp : public ofBaseApp {
    ofxGameLUT grade;
    ofFbo scene;
    DemoScene demo;
    int preset = 1;
    bool split = true, ok = false;

  public:
    void setup() override;
    void draw() override;
    void keyPressed(int key) override;
    void windowResized(int w, int h) override;
    void dragEvent(ofDragInfo info) override;
};
