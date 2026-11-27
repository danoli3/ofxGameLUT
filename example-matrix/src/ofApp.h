#pragma once
#include "ofxGameLUT.h"
#include "ofxImGui.h"

class ofApp : public ofBaseApp {
  public:
    std::string initialPath;
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void mousePressed(int x, int y, int button) override;
    void mouseDragged(int x, int y, int button) override;
    void mouseReleased(int x, int y, int button) override;
    void dragEvent(ofDragInfo info) override;
    void windowResized(int w, int h) override;

  private:
    enum class View { Split, Source, Graded };
    ofxGameLUT grade;
    ofImage image;
    ofVideoPlayer video;
    ofRectangle picture;
    View view = View::Split;
    ofxImGui::Gui gui;
    ImGuiTextFilter presetFilter;
    bool showControls = true, guiReady = false, draggingSplit = false;
    int presetCategory = 0;
    bool ready = false, isVideo = false, paused = false;
    int preset = 1;
    float split = .5f;
    float uiScale = 1.f;
    std::string sourceName, message;
    bool loadMedia(const std::string &path);
    const ofTexture *mediaTexture();
    void moveSplit(int x);
    void drawError();
    void drawGui();
};
