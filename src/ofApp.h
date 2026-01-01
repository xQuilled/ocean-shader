#pragma once

#include "ofMain.h"
#include "ofxGui.h"

class ofApp : public ofBaseApp {

public:
  void setup() override;
  void update() override;
  void draw() override;
  void exit() override;

  void keyPressed(int key) override;
  void keyReleased(int key) override;
  void mouseMoved(int x, int y) override;
  void mouseDragged(int x, int y, int button) override;
  void mousePressed(int x, int y, int button) override;
  void mouseReleased(int x, int y, int button) override;
  void mouseScrolled(int x, int y, float scrollX, float scrollY) override;
  void mouseEntered(int x, int y) override;
  void mouseExited(int x, int y) override;
  void windowResized(int w, int h) override;
  void dragEvent(ofDragInfo dragInfo) override;
  void gotMessage(ofMessage msg) override;

  void updateGUI();
  void setupGUI();

  ofCubeMap cubeMap;
  ofEasyCam cam;
  ofShader shader;
  ofShader blurShader;
  ofShader compositeShader;
  ofShader skyboxShader;
  ofTexture waterNormalMap;
  ofPlanePrimitive plane;
  glm::vec2 planeSize = glm::vec2(512, 512);
  int planeSubdivisions = 256;

  static const int NUM_WAVES = 6;
  glm::vec2 directions[NUM_WAVES];
  float speeds[NUM_WAVES];
  float steepness[NUM_WAVES];
  float amplitudes[NUM_WAVES];
  float wavelengths[NUM_WAVES];

  ofFloatColor waterColor = ofFloatColor(0.0, 0.05, 0.1);
  float normalMapStength = 1.0f;
  float waterNormalMapSize1 = 12.0f;
  float waterNormalMapSize2 = 15.0f;
  glm::vec2 waterNormalMapDirection1 = glm::vec2(0.3f, 0.0f);
  glm::vec2 waterNormalMapDirection2 = glm::vec2(0.1f, 0.1f);
  float exposure = 1.0f;
  glm::vec3 lightDir = glm::vec3(-0.14, -0.2, -1.0);
  ofFloatColor sunColor = ofFloatColor(1.0, 0.8, 0.6);
  float specularPower = 128.0f;
  ofFloatColor absorptionCoeff = ofFloatColor(0.2, 0.07, 0.02);
  float absorptionDistance = 0.1;
  float saturation = 1.0f;
  float contrast = 1.0f;

  ofFbo fbo;
  ofFbo pingPong[2];
  bool bloom = false;
  float bloomThreshold = 1.0f;
  int bloomBlurPasses = 5;
  bool debugDraw = false;

  // GUI Panels
  ofxPanel waveGui;
  ofParameter<float> amplitudeParams[NUM_WAVES];
  ofParameter<float> speedParams[NUM_WAVES];
  ofParameter<float> steepnessParams[NUM_WAVES];
  ofParameter<float> wavelengthParams[NUM_WAVES];
  ofParameter<float> directionAngleParams[NUM_WAVES];

  ofxPanel oceanGui;
  ofParameter<ofFloatColor> waterColorParam;
  ofParameter<ofFloatColor> absorptionCoeffParam;
  ofParameter<float> absorptionDistanceParam;
  ofParameter<float> normalMapStrengthParam;
  ofParameter<float> waterNormalMapSize1Param;
  ofParameter<float> waterNormalMapSize2Param;
  ofParameter<glm::vec2> waterNormalMapDirection1Param;
  ofParameter<glm::vec2> waterNormalMapDirection2Param;
  ofParameter<float> specularPowerParam;

  ofxPanel lightingGui;
  ofParameter<glm::vec3> lightDirParam;
  ofParameter<ofFloatColor> sunColorParam;
  ofParameter<float> exposureParam;
  ofParameter<int> skyboxIndexParam;
  ofParameter<float> fogStartParam;
  ofParameter<float> fogEndParam;
  ofParameter<glm::vec2> planeSizeParam;
  ofParameter<int> planeSubdivisionsParam;

  ofxPanel postProcessGui;
  ofParameter<bool> bloomParam;
  ofParameter<float> bloomThresholdParam;
  ofParameter<int> bloomBlurPassesParam;
  ofParameter<float> saturationParam;
  ofParameter<float> contrastParam;
  ofParameter<bool> debugDrawParam;
  float fogStart = 500.0f;
  float fogEnd = 512.0f;
  int skyboxIndex = 1;
  // list of available skybox HDR texture paths
  std::vector<std::string> skyboxTextures;
  void setSkyboxTexture(int index);

  bool guiVisible = true;
  bool fpsVisible = true;
};
