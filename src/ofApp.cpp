#include "ofApp.h"

//--------------------------------------------------------------
void ofApp::setup() {
  ofEnableDepthTest();
  ofDisableArbTex();
  ofEnableNormalizedTexCoords();

  ofFboSettings s;
  s.internalformat = GL_RGBA32F;
  s.width = ofGetWidth();
  s.height = ofGetHeight();
  s.numColorbuffers = 2;
  s.useDepth = true;
  fbo.allocate(s);

  // allocate ping-pong fbos for gaussian blur
  ofFboSettings p;
  p.internalformat = GL_RGBA32F;
  p.width = ofGetWidth();
  p.height = ofGetHeight();
  p.numColorbuffers = 1;
  p.useDepth = false;
  pingPong[0].allocate(p);
  pingPong[1].allocate(p);

  cubeMap.load("textures/001.hdr", 1024);
  cubeMap.setExposure(exposure);

  ofLoadImage(waterNormalMap, "textures/normalMap.png");
  waterNormalMap.setTextureWrap(GL_REPEAT, GL_REPEAT);

  shader.load("shaders/ocean");
  compositeShader.load("shaders/composite");
  blurShader.load("shaders/blur");
  skyboxShader.load("shaders/skybox");

  if (!shader.isLoaded()) {
    ofLogError() << "Shader failed to load!";
    ofExit();
  }

  if (!blurShader.isLoaded()) {
    ofLogWarning() << "Blur shader failed to load!";
  }
  if (!compositeShader.isLoaded()) {
    ofLogWarning()
        << "Composite shader failed to load!";
  }

  plane.set(planeSize.x, planeSize.y, planeSubdivisions, planeSubdivisions);
  plane.mapTexCoords(0, 0, planeSize.x, planeSize.y);
  plane.rotateDeg(-90, 1, 0, 0);
  cam.setPosition(glm::vec3(0, 10, -250));
  cam.lookAt(glm::vec3(0, 0, 0));

  // initialize wave parameters
  directions[0] = glm::normalize(glm::vec2(1.0f, 0.2f));
  directions[1] = glm::normalize(glm::vec2(0.8f, 0.9f));
  directions[2] = glm::normalize(glm::vec2(-0.3f, 1.0f));
  directions[3] = glm::normalize(glm::vec2(0.5f, -0.6f));
  directions[4] = glm::normalize(glm::vec2(-0.7f, 0.3f));
  directions[5] = glm::normalize(glm::vec2(0.9f, -0.4f));

  speeds[0] = 0.8f;
  speeds[1] = 1.0f;
  speeds[2] = 1.3f;
  speeds[3] = 1.8f;
  speeds[4] = 2.2f;
  speeds[5] = 3.0f;

  steepness[0] = 1.0f;
  steepness[1] = 0.9f;
  steepness[2] = 0.8f;
  steepness[3] = 0.7f;
  steepness[4] = 0.25f;
  steepness[5] = 0.15f;

  amplitudes[0] = 1.1f;
  amplitudes[1] = 1.0f;
  amplitudes[2] = 0.75f;
  amplitudes[3] = 0.4f;
  amplitudes[4] = 0.2f;
  amplitudes[5] = 0.1f;

  wavelengths[0] = 80.0f;
  wavelengths[1] = 60.0f;
  wavelengths[2] = 35.0f;
  wavelengths[3] = 18.0f;
  wavelengths[4] = 8.0f;
  wavelengths[5] = 6.0f;

  // populate known skybox texture paths
  skyboxTextures.clear();
  for (int i = 1; i <= 7; ++i) {
    char buf[64];
    sprintf(buf, "textures/%03d.hdr", i);
    skyboxTextures.push_back(std::string(buf));
  }
  setSkyboxTexture(skyboxIndex);

  setupGUI();
}

void ofApp::setupGUI() {


  waveGui.setup("Wave Controls");
  for (int i = 0; i < NUM_WAVES; ++i) {
    float angDeg = glm::degrees(atan2(directions[i].y, directions[i].x));
    amplitudeParams[i].set("Amp " + ofToString(i + 1), amplitudes[i], 0.0f,
                           10.0f);
    waveGui.add(amplitudeParams[i]);

    speedParams[i].set("Speed " + ofToString(i + 1), speeds[i], 0.0f, 10.0f);
    waveGui.add(speedParams[i]);

    steepnessParams[i].set("Steep " + ofToString(i + 1), steepness[i], 0.0f,
                           2.0f);
    waveGui.add(steepnessParams[i]);

    wavelengthParams[i].set("Wlen " + ofToString(i + 1), wavelengths[i], 1.0f,
                            300.0f);
    waveGui.add(wavelengthParams[i]);

    directionAngleParams[i].set("Dir " + ofToString(i + 1), angDeg, -180.0f,
                                180.0f);
    waveGui.add(directionAngleParams[i]);
  }

  oceanGui.setup("Ocean Rendering");
  waterColorParam.set("Water Color", waterColor, ofFloatColor(0.0, 0.0, 0.0),
                      ofFloatColor(1.0, 1.0, 1.0));
  oceanGui.add(waterColorParam);
  absorptionCoeffParam.set("Absorption Coeff", absorptionCoeff,
                           ofFloatColor(0.0, 0.0, 0.0),
                           ofFloatColor(1.0, 1.0, 1.0));
  oceanGui.add(absorptionCoeffParam);
  absorptionDistanceParam.set("Absorption Distance", absorptionDistance, 0.0f,
                              1.0f);
  oceanGui.add(absorptionDistanceParam);
  normalMapStrengthParam.set("Normal Map Strength", normalMapStength, 0.0f,
                             5.0f);
  oceanGui.add(normalMapStrengthParam);
  waterNormalMapSize1Param.set("Water Normal Size 1", waterNormalMapSize1, 0.0f, 100.0f);
  oceanGui.add(waterNormalMapSize1Param);
  waterNormalMapSize2Param.set("Water Normal Size 2", waterNormalMapSize2, 0.0f, 100.0f);
  oceanGui.add(waterNormalMapSize2Param);
  waterNormalMapDirection1Param.set("Water Normal Dir 1", waterNormalMapDirection1, glm::vec2(-1.0f, -1.0f), glm::vec2(1.0f, 1.0f));
  oceanGui.add(waterNormalMapDirection1Param);
  waterNormalMapDirection2Param.set("Water Normal Dir 2", waterNormalMapDirection2, glm::vec2(-1.0f, -1.0f), glm::vec2(1.0f, 1.0f));
  oceanGui.add(waterNormalMapDirection2Param);
  specularPowerParam.set("Specular Power", specularPower, 1.0f, 512.0f);
  oceanGui.add(specularPowerParam);

  lightingGui.setup("Lighting and Environment");
  lightDirParam.set("Light Direction", lightDir, glm::vec3(-1.0f, -1.0f, -1.0f),
                    glm::vec3(1.0f, 1.0f, 1.0f));
  lightingGui.add(lightDirParam);
  sunColorParam.set("Sun Color", sunColor, ofFloatColor(0.0f, 0.0f, 0.0f),
                    ofFloatColor(1.0f, 1.0f, 1.0f));
  lightingGui.add(sunColorParam);
  exposureParam.set("Exposure", exposure, 0.0f, 2.0f);
  lightingGui.add(exposureParam);
  skyboxIndexParam.set("Skybox Index", skyboxIndex, 1, 7);
  lightingGui.add(skyboxIndexParam);
  fogStartParam.set("Fog Start", fogStart, 0.0f, 5000.0f);
  lightingGui.add(fogStartParam);
  fogEndParam.set("Fog End", fogEnd, 1.0f, 8192.0f);
  lightingGui.add(fogEndParam);
  planeSizeParam.set("Plane Size", planeSize, glm::vec2(0.0f, 0.0f),
                     glm::vec2(2048.0f, 2048.0f));
  lightingGui.add(planeSizeParam);
  planeSubdivisionsParam.set("Plane Subdivisions", planeSubdivisions, 1, 1024);
  lightingGui.add(planeSubdivisionsParam);

  postProcessGui.setup("Post-Processing");
  bloomParam.set("Bloom", bloom);
  postProcessGui.add(bloomParam);
  bloomThresholdParam.set("Bloom Threshold", bloomThreshold, 0.0f, 2.0f);
  postProcessGui.add(bloomThresholdParam);
  bloomBlurPassesParam.set("Bloom Blur Passes", bloomBlurPasses, 1, 10);
  postProcessGui.add(bloomBlurPassesParam);
  saturationParam.set("Saturation", saturation, 0.0f, 2.0f);
  postProcessGui.add(saturationParam);
  contrastParam.set("Contrast", contrast, 0.0f, 2.0f);
  postProcessGui.add(contrastParam);
  debugDrawParam.set("Debug Bloom Draw", debugDraw);
  postProcessGui.add(debugDrawParam);

  waveGui.setPosition(10, 10);
  oceanGui.setPosition(220, 10);
  lightingGui.setPosition(430, 10);
  postProcessGui.setPosition(650, 10);

}

void ofApp::updateGUI() {
  for (int i = 0; i < NUM_WAVES; ++i) {
    amplitudes[i] = amplitudeParams[i].get();
    speeds[i] = speedParams[i].get();
    steepness[i] = steepnessParams[i].get();
    wavelengths[i] = wavelengthParams[i].get();
    float angDeg = directionAngleParams[i].get();
    float rad = glm::radians(angDeg);
    directions[i] = glm::normalize(glm::vec2(cos(rad), sin(rad)));
  }
  debugDraw = debugDrawParam.get();
  waterColor = waterColorParam.get();
  exposure = exposureParam.get();
  normalMapStength = normalMapStrengthParam.get();
  waterNormalMapSize1 = waterNormalMapSize1Param.get();
  waterNormalMapSize2 = waterNormalMapSize2Param.get();
  waterNormalMapDirection1 = waterNormalMapDirection1Param.get();
  waterNormalMapDirection2 = waterNormalMapDirection2Param.get();
  bloom = bloomParam.get();
  lightDir = lightDirParam.get();
  bloomThreshold = bloomThresholdParam.get();
  bloomBlurPasses = bloomBlurPassesParam.get();
  planeSize = planeSizeParam.get();
  planeSubdivisions = planeSubdivisionsParam.get();
  sunColor = sunColorParam.get();
  absorptionDistance = absorptionDistanceParam.get();

  absorptionCoeff = absorptionCoeffParam.get();
  specularPower = specularPowerParam.get();
  saturation = saturationParam.get();
  contrast = contrastParam.get();

  fogStart = fogStartParam.get();
  fogEnd = fogEndParam.get();

  int newSkyboxIndex = skyboxIndexParam.get();
  if (newSkyboxIndex != skyboxIndex) {
    setSkyboxTexture(newSkyboxIndex);
  }

  plane.set(planeSize.x, planeSize.y, planeSubdivisions, planeSubdivisions);
  plane.mapTexCoords(0, 0, planeSize.x, planeSize.y);
}

//--------------------------------------------------------------
void ofApp::update() {}

//--------------------------------------------------------------
void ofApp::draw() {
  if (bloom) {
    fbo.begin();
    fbo.activateAllDrawBuffers();
    ofClear(0, 0, 0, 255);
  }

  cam.begin();

  cubeMap.setExposure(exposure);

  skyboxShader.begin();
  skyboxShader.setUniformMatrix4f("viewMatrix", cam.getModelViewMatrix());
  skyboxShader.setUniformMatrix4f("projectionMatrix",
                                  cam.getProjectionMatrix());
  skyboxShader.setUniformMatrix4f("modelViewProjectionMatrix",
                                  cam.getModelViewProjectionMatrix());
  skyboxShader.setUniform1i("bloom", bloom);
  skyboxShader.setUniform1f("uExposure", exposure);
  skyboxShader.setUniform1f("uIsHDR", 0.0f);
  skyboxShader.setUniform1f("threshold", bloomThreshold);

  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMap.getTextureId());
  skyboxShader.setUniform1i("uCubeMap", 0);

  ofPushStyle();
  ofDisableDepthTest();
  ofDrawBox(0, 0, 0, 100);
  ofEnableDepthTest();
  ofPopStyle();

  skyboxShader.end();

  shader.begin();

  shader.setUniform1f("time", ofGetElapsedTimef());
  shader.setUniform1f("exposure", exposure);
  shader.setUniform2fv("uDirection", &directions[0].x, NUM_WAVES);
  shader.setUniform1fv("uSpeed", speeds, NUM_WAVES);
  shader.setUniform1fv("uSteepness", steepness, NUM_WAVES);
  shader.setUniform1fv("uAmplitude", amplitudes, NUM_WAVES);
  shader.setUniform1fv("uWavelength", wavelengths, NUM_WAVES);

  // bloom
  shader.setUniform1f("threshold", bloomThreshold);
  shader.setUniform1i("bloom", bloom);

  shader.setUniformMatrix4f("view", cam.getModelViewMatrix());
  shader.setUniformMatrix4f("projection", cam.getProjectionMatrix());
  shader.setUniform3f("viewPos", cam.getPosition());

  // light direction
  shader.setUniform3f("lightDir", glm::normalize(lightDir));

  // sun color
  shader.setUniform3f("sunColor", sunColor);

  // absorption
  shader.setUniform1f("absorptionDistance", absorptionDistance);
  // absorption coefficient
  shader.setUniform3f("absorptionCoeff", absorptionCoeff.r, absorptionCoeff.g,
                      absorptionCoeff.b);
  // specular power
  shader.setUniform1f("specularPower", specularPower);

  // water color
  shader.setUniform3f("waterColor", waterColor);

  // set water normal map
  shader.setUniformTexture("waterNormalMap", waterNormalMap, 1);
  shader.setUniform1f("normalMapStrength", normalMapStength);
  shader.setUniform2f("waterNormalMapSize", waterNormalMap.getWidth(),
                      waterNormalMap.getHeight());
  shader.setUniform1f("waterNormalMapSize1", waterNormalMapSize1);
  shader.setUniform1f("waterNormalMapSize2", waterNormalMapSize2);
  shader.setUniform2f("waterNormalMapDirection1", waterNormalMapDirection1.x, waterNormalMapDirection1.y);
  shader.setUniform2f("waterNormalMapDirection2", waterNormalMapDirection2.x, waterNormalMapDirection2.y);

  // fog parameters (distance fade)
  shader.setUniform1f("fogStart", fogStart);
  shader.setUniform1f("fogEnd", fogEnd);

  shader.setUniformMatrix4f("world", plane.getGlobalTransformMatrix());

  plane.draw();

  shader.end();
  cam.end();

  // blur pass
  if (bloom) {
    fbo.end();
    ofDisableDepthTest();
    bool horizontal = true;
    bool firstIteration = true;
    int last = 0;
    for (int i = 0; i < bloomBlurPasses * 2; ++i) {
      int write = horizontal ? 0 : 1;
      int read = horizontal ? 1 : 0;

      pingPong[write].begin();
      pingPong[write].activateAllDrawBuffers();
      ofClear(0, 0, 0, 255);
      blurShader.begin();
      blurShader.setUniform1i("horizontal", horizontal ? 1 : 0);
      if (firstIteration) {
        blurShader.setUniformTexture("image", fbo.getTexture(1), 0);
      } else {
        blurShader.setUniformTexture("image", pingPong[read].getTexture(), 0);
      }
      ofSetColor(255);
      ofDrawRectangle(0, 0, ofGetWidth(), ofGetHeight());
      blurShader.end();
      pingPong[write].end();

      last = write;
      horizontal = !horizontal;
      if (firstIteration) {
        firstIteration = false;
      }
    }

    // composite pass
    compositeShader.begin();
    compositeShader.setUniform1f("exposure", exposure);
    compositeShader.setUniformTexture("scene", fbo.getTexture(0), 0);
    compositeShader.setUniformTexture("bloomBlur", pingPong[last].getTexture(),
                                      1);
    compositeShader.setUniform1f("uSaturation", saturation);
    compositeShader.setUniform1f("uContrast", contrast);
    ofSetColor(255);
    ofDrawRectangle(0, 0, ofGetWidth(), ofGetHeight());
    compositeShader.end();
    ofEnableDepthTest();

    // debug thumbnails
    if (debugDraw) {
      int tw = ofGetWidth() / 4;
      int th = ofGetHeight() / 4;
      ofSetColor(255);
      fbo.getTexture(0).draw(10, 10, tw, th);
      ofDrawBitmapStringHighlight("scene", 10, 10 + th + 12);
      fbo.getTexture(1).draw(20 + tw, 10, tw, th);
      ofDrawBitmapStringHighlight("bright", 20 + tw, 10 + th + 12);
      pingPong[last].getTexture().draw(30 + tw * 2, 10, tw, th);
      ofDrawBitmapStringHighlight("blurred", 30 + tw * 2, 10 + th + 12);
    }
  }

  // draw GUI last so it overlays the scene
  ofDisableDepthTest();
  if (guiVisible) {
    waveGui.draw();
    oceanGui.draw();
    lightingGui.draw();
    postProcessGui.draw();
  }
  if (fpsVisible) {
    ofSetColor(255);
    ofDrawBitmapString(ofToString(ofGetFrameRate(), 2), 10, 10);
  }

  ofEnableDepthTest();
}

//--------------------------------------------------------------
void ofApp::setSkyboxTexture(int index) {
  int idx = index;
  if (idx < 1)
    idx = 1;
  if (idx > 8)
    idx = 8;
  char buf[64];
  sprintf(buf, "textures/%03d.hdr", idx);
  ofLogNotice() << "Loading skybox " << buf;
  cubeMap.load(buf, 1024);
  cubeMap.setExposure(exposure);
  skyboxIndex = idx;
}

//--------------------------------------------------------------
void ofApp::exit() {}

//--------------------------------------------------------------
void ofApp::keyPressed(int key) {
  if (key == 'g' || key == 'G') {
    guiVisible = !guiVisible;
  }

  if (key == 'h' || key == 'H') {
    fpsVisible = !fpsVisible;
  }

  if (key == 'a' || key == 'A') {
    updateGUI();
  }

  if (key == OF_KEY_F11 || key == 'f' || key == 'F') {
    ofToggleFullscreen();
  }

  if (key == OF_KEY_F12) {
    ofSaveScreen("screenshot.png");
  }
}

//--------------------------------------------------------------
void ofApp::keyReleased(int key) {}

//--------------------------------------------------------------
void ofApp::mouseMoved(int x, int y) {}

//--------------------------------------------------------------
void ofApp::mouseDragged(int x, int y, int button) {}

//--------------------------------------------------------------
void ofApp::mousePressed(int x, int y, int button) {}

//--------------------------------------------------------------
void ofApp::mouseReleased(int x, int y, int button) {}

//--------------------------------------------------------------
void ofApp::mouseScrolled(int x, int y, float scrollX, float scrollY) {}

//--------------------------------------------------------------
void ofApp::mouseEntered(int x, int y) {}

//--------------------------------------------------------------
void ofApp::mouseExited(int x, int y) {}

//--------------------------------------------------------------
void ofApp::windowResized(int w, int h) {
  fbo.allocate(w, h, GL_RGBA32F);
  pingPong[0].allocate(w, h, GL_RGBA32F);
  pingPong[1].allocate(w, h, GL_RGBA32F);
}

//--------------------------------------------------------------
void ofApp::gotMessage(ofMessage msg) {}

//--------------------------------------------------------------
void ofApp::dragEvent(ofDragInfo dragInfo) {}
