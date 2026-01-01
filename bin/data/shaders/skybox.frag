OF_GLSL_SHADER_HEADER

in vec3 oTexCoords;

uniform samplerCube uCubeMap;
uniform float uIsHDR;
uniform float uExposure = 1.0;
uniform float uRoughness = 0.0;
uniform float uMaxMips = 1;

layout(location = 0) out vec4 FRAGCOLOR;
layout(location = 1) out vec4 BrightColor;
uniform float threshold = 1.0;

vec3 getEnvColor(in vec3 aR, in float aroughness) {
  float lod = aroughness * (uMaxMips - 1.0);
  vec3 ai = textureLod(uCubeMap, aR, floor(lod)).rgb;
  vec3 ab = textureLod(uCubeMap, aR, clamp(ceil(lod), floor(lod), uMaxMips - 1.0)).rgb;
  return mix(ai, ab, lod - floor(lod));
}

void main() {
  vec3 envColor = vec3(0.0);
  if (uMaxMips > 1.0 && uRoughness > 0.0) {
    envColor = getEnvColor(oTexCoords, uRoughness);
  } else {
    envColor = texture(uCubeMap, oTexCoords).rgb;
  }

  if (uIsHDR > 0.5) {
    //envColor = envColor / (envColor + vec3(1.0));
    // exposure tone mapping
    vec3 mapped = vec3(1.0) - exp(-envColor * uExposure);

    // gamma correction
    envColor = pow(mapped, vec3(1.0 / 2.2));

    //envColor = envColor / (envColor + vec3(1.0));
    //envColor = pow(envColor, vec3(1.0/2.2));
  } else {
    // gamma correction
    envColor = pow(envColor, vec3(1.0 / max(uExposure * 2.2, 0.1)));
  }

  FRAGCOLOR = vec4(clamp(envColor, 0.0, 1.0), 1.0);

  // compute luminance and output a bright-pass to the second render target
  float brightness = dot(FRAGCOLOR.rgb, vec3(0.2126, 0.7152, 0.0722));
  if (brightness > threshold)
    BrightColor = vec4(FRAGCOLOR.rgb * FRAGCOLOR.a, 1.0);
  else
    BrightColor = vec4(0.0, 0.0, 0.0, 1.0);
}
