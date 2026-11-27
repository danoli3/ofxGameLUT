#include "ofApp.h"
#include <cstdlib>

void ofApp::setup() {
    ofSetWindowTitle("Simulation / LUT");
    ofSetVerticalSync(true);
    ofSetCircleResolution(96);
    ofSetDrawBitmapMode(OF_BITMAPMODE_MODEL);
    guiReady = (gui.setup(nullptr, false, ImGuiConfigFlags_NavEnableKeyboard, false) &
                ofxImGui::Success) != 0;
    if (guiReady) {
        ImGui::GetIO().IniFilename = nullptr;
        ImGui::StyleColorsDark();
        auto &style = ImGui::GetStyle();
        style.WindowRounding = 8;
        style.FrameRounding = 4;
        style.WindowPadding = ImVec2(16, 16);
#if IMGUI_VERSION_NUM >= 19200
        style.FontSizeBase = 16;
#endif
    }
    ofSetBackgroundAuto(true);
    ready = grade.setup() && grade.setPreset(ofxGameLUT::Preset::SimulationGreen);
    grade.setStrength(.85f);
    loadMedia(initialPath.empty() ? ofToDataPath("lobby-neutral.png", true) : initialPath);
    windowResized(ofGetWidth(), ofGetHeight());
}

bool ofApp::loadMedia(const std::string &path) {
    const std::string ext = ofToLower(ofFilePath::getFileExt(path));
    bool movie = ext == "mov" || ext == "mp4" || ext == "m4v" || ext == "avi" || ext == "mkv";
    if (movie) {
        video.close();
        if (!video.load(path)) {
            message = "Could not open video: " + path;
            return false;
        }
        isVideo = true;
        paused = false;
        video.setLoopState(OF_LOOP_NORMAL);
        video.play();
    } else {
        ofImage next;
        if (!next.load(path)) {
            message = "Could not open image: " + path;
            return false;
        }
        image = std::move(next);
        video.close();
        isVideo = false;
    }
    sourceName = ofFilePath::getFileName(path);
    message.clear();
    windowResized(ofGetWidth(), ofGetHeight());
    return true;
}
const ofTexture *ofApp::mediaTexture() {
    if (isVideo)
        return video.isLoaded() && video.getTexture().isAllocated() ? &video.getTexture() : nullptr;
    return image.isAllocated() ? &image.getTexture() : nullptr;
}
void ofApp::update() {
    if (isVideo)
        video.update();
}
void ofApp::windowResized(int w, int h) {
    if (auto window = dynamic_cast<ofAppGLFWWindow *>(ofGetWindowPtr()))
        uiScale = std::max(1.f, float(window->getPixelScreenCoordScale()));
    const float logicalWidth = w / uiScale, logicalHeight = h / uiScale;
    float sourceW = image.isAllocated() ? image.getWidth() : 16;
    float sourceH = image.isAllocated() ? image.getHeight() : 9;
    if (isVideo && video.getWidth() > 0) {
        sourceW = video.getWidth();
        sourceH = video.getHeight();
    }
    ofRectangle available(24, 24, std::max(1.f, logicalWidth - 48),
                          std::max(1.f, logicalHeight - 48));
    picture = ofRectangle(0, 0, sourceW, sourceH);
    picture.scaleTo(available, OF_SCALEMODE_FIT);
}
void ofApp::draw() {
    ofBackground(12, 15, 17);
    const auto texture = mediaTexture();
    if (ready && texture) {
        ofPushStyle();
        ofSetColor(255);
        ofDisableAlphaBlending();
        const ofTexture *baseline = texture;
        ofPushMatrix();
        ofScale(uiScale, uiScale);
        if (view == View::Source)
            baseline->draw(picture);
        else {
            if (!grade.draw(*baseline, picture.x, picture.y, picture.width, picture.height))
                message = grade.getLastError();
            if (view == View::Split && split > 0) {
                baseline->drawSubsection(picture.x, picture.y, picture.width * split,
                                         picture.height, 0, 0, baseline->getWidth() * split,
                                         baseline->getHeight());
            }
        }
        if (view == View::Split) {
            const float x = picture.x + picture.width * split;
            ofSetColor(224, 244, 229);
            ofSetLineWidth(1);
            ofDrawLine(x, picture.y, x, picture.getBottom());
            ofFill();
            const float cy = picture.getCenter().y;
            ofSetColor(15, 24, 21);
            ofDrawCircle(x, cy, 11);
            ofSetColor(224, 244, 229);
            ofDrawCircle(x, cy, 9);
            ofSetColor(30, 60, 43);
            ofSetLineWidth(2);
            ofDrawLine(x - 2, cy - 3, x - 5, cy);
            ofDrawLine(x - 5, cy, x - 2, cy + 3);
            ofDrawLine(x + 2, cy - 3, x + 5, cy);
            ofDrawLine(x + 5, cy, x + 2, cy + 3);
        }
        ofPopMatrix();
        ofPopStyle();
    }
    ofPushMatrix();
    ofScale(uiScale, uiScale);
    drawError();
    ofPopMatrix();
    drawGui();
    if (std::getenv("OFX_GAME_LUT_SMOKE") && ofGetFrameNum() > 5) {
        ofLogNotice() << "MATRIX MOCKUP SMOKE frames=" << ofGetFrameNum()
                      << " source=" << sourceName << " size=" << (texture ? texture->getWidth() : 0)
                      << "x" << (texture ? texture->getHeight() : 0)
                      << " framebuffer=" << ofGetWidth() << "x" << ofGetHeight()
                      << " uiScale=" << uiScale << " GL=" << glGetString(GL_VERSION)
                      << " ImGui=" << (guiReady ? ImGui::GetVersion() : "unavailable");
        if (std::getenv("OFX_GAME_LUT_SNAPSHOT")) {
            ofImage screenshot;
            screenshot.grabScreen(0, 0, ofGetWidth(), ofGetHeight());
            screenshot.save("/tmp/ofxGameLUT-matrix-public-preview.png");
        }
        ofExit(ready && guiReady && texture && message.empty() ? 0 : 1);
    }
}
void ofApp::drawError() {
    if (ready && guiReady && message.empty())
        return;
    const std::string error = !message.empty()                ? message
                              : !grade.getLastError().empty() ? grade.getLastError()
                                                              : "Setup failed";
    ofDrawBitmapStringHighlight(error, 24, 24);
}
void ofApp::keyPressed(int key) {
    if (guiReady && gui.wantsCaptureKeyboard())
        return;
    if (key == OF_KEY_TAB)
        showControls = !showControls;
    if (key == '[' || key == ']') {
        const auto &presets = ofxGameLUT::getPresets();
        const int count = static_cast<int>(presets.size());
        preset = (preset + (key == ']' ? 1 : count - 1)) % count;
        if (!grade.setPreset(presets[preset].preset))
            message = grade.getLastError();
    }
    if (key >= '1' && key <= '6') {
        preset = key - '1';
        if (!grade.setPreset(static_cast<ofxGameLUT::Preset>(preset)))
            message = grade.getLastError();
    }
    const float strengthStep = ofGetKeyPressed(OF_KEY_SHIFT) ? .001f : .01f;
    if (key == '+' || key == '=')
        grade.setStrength(grade.getStrength() + strengthStep);
    if (key == '-')
        grade.setStrength(grade.getStrength() - strengthStep);
    if (key == OF_KEY_LEFT || key == OF_KEY_RIGHT) {
        const float step = 1.f / std::max(1.f, picture.width * uiScale);
        split = ofClamp(split + (key == OF_KEY_RIGHT ? step : -step), 0.f, 1.f);
    }
    if (key == ' ')
        view = static_cast<View>((static_cast<int>(view) + 1) % 3);
    if (key == 'r' || key == 'R')
        loadMedia(ofToDataPath("lobby-neutral.png", true));
    if (key == 'p' || key == 'P') {
        paused = !paused;
        if (isVideo)
            video.setPaused(paused);
    }
    if (key == 'f' || key == 'F')
        ofToggleFullscreen();
}
void ofApp::moveSplit(int x) {
    if (picture.width > 0)
        split = ofClamp((x / uiScale - picture.x) / picture.width, 0, 1);
}
void ofApp::mousePressed(int x, int y, int button) {
    draggingSplit = false;
    if (guiReady && gui.wantsCaptureMouse())
        return;
    if (button == 0 && view == View::Split && picture.inside(x / uiScale, y / uiScale)) {
        draggingSplit = true;
        moveSplit(x);
    }
}
void ofApp::mouseDragged(int x, int y, int button) {
    if (button == 0 && draggingSplit)
        moveSplit(x);
}
void ofApp::mouseReleased(int, int, int) { draggingSplit = false; }
void ofApp::dragEvent(ofDragInfo info) {
    if (!info.files.empty()) {
        if (ofToLower(ofFilePath::getFileExt(info.files.front())) == "cube") {
            if (!grade.loadCube(info.files.front()))
                message = grade.getLastError();
        } else
            loadMedia(info.files.front());
    }
}

void ofApp::drawGui() {
    if (!guiReady)
        return;
    // ImGui's GLFW backend works in logical points and handles the 2x Retina
    // framebuffer itself. Draw after grading, outside the oF uiScale matrix.
    gui.begin();
    if (showControls) {
        ImGui::SetNextWindowPos(ImVec2(std::max(24.f, ofGetWidth() / uiScale - 344.f), 24),
                                ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(320, 560), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("LUT", &showControls, ImGuiWindowFlags_None)) {
            const auto &presets = ofxGameLUT::getPresets();
            ImGui::SetNextItemWidth(-1);
            ImGui::Combo("##category", &presetCategory, "All\0Film\0Social\0Underwater\0");
            ImGui::SetNextItemWidth(-1);
            if (ImGui::InputTextWithHint("##search", "Search", presetFilter.InputBuf,
                                         IM_ARRAYSIZE(presetFilter.InputBuf)))
                presetFilter.Build();
            if (ImGui::BeginChild("##presets", ImVec2(0, 220), true)) {
                for (std::size_t i = 0; i < presets.size(); ++i) {
                    const auto &look = presets[i];
                    const bool social = std::string(look.category) == "Social";
                    const bool underwater = std::string(look.category) == "Underwater";
                    if ((presetCategory == 1 && (social || underwater)) ||
                        (presetCategory == 2 && !social) || (presetCategory == 3 && !underwater) ||
                        !presetFilter.PassFilter(look.name))
                        continue;
                    if (ImGui::Selectable(look.name, grade.getLUT().title == look.name)) {
                        if (grade.setPreset(look.preset)) {
                            preset = static_cast<int>(i);
                            message.clear();
                        } else
                            message = grade.getLastError();
                    }
                }
            }
            ImGui::EndChild();
            const auto info =
                ofxGameLUTCPU::Data::presetInfo(static_cast<ofxGameLUT::Preset>(preset));
            float strength = grade.getStrength();
            ImGui::SetNextItemWidth(-1);
            if (ImGui::SliderFloat("##strength", &strength, 0, 1, "Strength %.3f",
                                   ImGuiSliderFlags_AlwaysClamp))
                grade.setStrength(strength);
            if (info && grade.getLUT().title == info->name) {
                if (ImGui::Button("Default"))
                    grade.setStrength(info->recommendedStrength);
            }
            ImGui::Separator();
            int selectedView = static_cast<int>(view);
            if (ImGui::Combo("View", &selectedView, "Split\0Source\0Graded\0"))
                view = static_cast<View>(selectedView);
            ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("##divider", &split, 0, 1, "Divider %.3f",
                               ImGuiSliderFlags_AlwaysClamp);
            if (isVideo && ImGui::Checkbox("Pause video", &paused))
                video.setPaused(paused);
            if (ImGui::Button("Load LUT")) {
                auto result = ofSystemLoadDialog("Choose a .cube LUT");
                if (result.bSuccess) {
                    if (grade.loadCube(result.getPath()))
                        message.clear();
                    else
                        message = grade.getLastError();
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Reset image"))
                loadMedia(ofToDataPath("lobby-neutral.png", true));
        }
        ImGui::End();
    }
    gui.end();
    gui.draw();
}
