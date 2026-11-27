#pragma once
#include "ofMain.h"
// Original geometry/colours. Numeric display-referred output into RGBA8.
struct DemoScene {
    ofEasyCam camera;
    ofLight light;
    void setup() {
        camera.setDistance(620);
        light.setPosition(-200, -250, 400);
        light.setDiffuseColor(ofFloatColor(1));
    }
    void draw(float w, float h) {
        ofBackground(24, 27, 32);
        ofEnableDepthTest();
        camera.begin(ofRectangle(0, 0, w, h));
        ofEnableLighting();
        light.enable();
        const float t = ofGetElapsedTimef();
        ofPushMatrix();
        ofRotateYDeg(t * 18);
        ofRotateXDeg(-12);
        for (int i = 0; i < 7; ++i) {
            ofSetColor(ofColor::fromHsb(i * 36, 230, 245));
            ofDrawSphere((i - 3) * 72, 35 * std::sin(t + i), 0, 28);
        }
        ofSetColor(210);
        ofPushMatrix();
        ofTranslate(0, 100, -70);
        ofRotateYDeg(-t * 28);
        ofDrawBox(115);
        ofPopMatrix();
        ofSetColor(235, 110, 30);
        ofDrawCone(-150, 110, -50, 42, 100);
        ofPopMatrix();
        light.disable();
        ofDisableLighting();
        camera.end();
        ofDisableDepthTest();
        // Neutral ramp and a generated colour chart remain in the graded scene.
        for (int i = 0; i < 32; ++i) {
            ofSetColor(i * 255 / 31);
            ofDrawRectangle(i * w / 32, h - 80, w / 32 + 1, 30);
        }
        for (int i = 0; i < 12; ++i) {
            ofSetColor(ofColor::fromHsb(i * 255 / 12, 180, 215));
            ofDrawRectangle(i * w / 12, h - 45, w / 12 + 1, 30);
        }
        ofSetColor(255);
    }
};
