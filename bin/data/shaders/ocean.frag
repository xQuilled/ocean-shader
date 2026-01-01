OF_GLSL_SHADER_HEADER

in vec3 FragPos;
in vec3 Normal;
in vec3 Tangent;
in vec3 Bitangent;
in vec2 vTexCoord;

uniform samplerCube skybox;

uniform vec3 lightDir;
uniform vec3 viewPos;
uniform vec3 waterColor;
uniform vec3 sunColor = vec3(1.0, 0.8, 0.6);
uniform float exposure;
uniform float threshold = 1.0;
uniform float specularPower = 128.0;
uniform vec3 absorptionCoeff = vec3(0.2, 0.07, 0.02);

uniform float absorptionDistance = 0.1;

uniform float waterNormalMapSize1 = 12.0;
uniform float waterNormalMapSize2 = 14.0;
uniform vec2 waterNormalMapDirection1 = vec2(0.2, 0.0);
uniform vec2 waterNormalMapDirection2 = vec2(0.1, 0.1);

uniform float normalMapStrength = 0.5;

// out vec4 FragColor;
layout(location = 0) out vec4 FragColor;
layout(location = 1) out vec4 BrightColor;

uniform float fogStart = 700;
uniform float fogEnd = 1024;

uniform float time;
uniform sampler2D waterNormalMap;

void main() {
  vec3 n1 = texture(waterNormalMap, vTexCoord / waterNormalMapSize1 + waterNormalMapDirection1 * time).rgb * 2.0 - 1.0;
  vec3 n2 = texture(waterNormalMap, vTexCoord / waterNormalMapSize2 + waterNormalMapDirection2 * time).rgb * 2.0 - 1.0;

  vec3 nMap = normalize(mix(n1, n2, 0.5));

  vec3 N = normalize(Normal);
  vec3 T = normalize(Tangent);
  vec3 B = normalize(Bitangent);
  mat3 TBN = mat3(T, B, N);
  vec3 worldNMap = normalize(TBN * nMap);
  N = normalize(mix(N, worldNMap, normalMapStrength));

  vec3 V = normalize(viewPos - FragPos);
  vec3 viewDir = normalize(-V);
  float dist = length(viewPos - FragPos);

  // fresnel schlick approximation
  float F0 = 0.02; // reflectance at normal incidence for water
  float fresnel = F0 + (1.0 - F0) * pow(1.0 - max(dot(N, V), 0.0), 5.0);

  // environment reflection (with exposure)
  vec3 skyboxR = reflect(-V, N);
  vec3 reflectionColor = texture(skybox, skyboxR).rgb;

  // had to dig into source code to find this :(
  vec3 mapped = vec3(1.0) - exp(-reflectionColor * exposure);
  // gamma correction
  reflectionColor = pow(mapped, vec3(1.0 / 2.2));

  // absorption (Beer-Lambert)
  vec3 absorption = exp(-absorptionCoeff * (dist * absorptionDistance));
  vec3 absorptionColor = waterColor * absorption;

  // fake transmission diffuse lighting
  float backDiffuse = max(dot(N, lightDir), 0.0);
  float thinness = smoothstep(0.0, 0.5, 1.0 - N.y);
  vec3 transmission = backDiffuse * thinness * (1.0 - fresnel) * absorption * sunColor * 2.0;

  // specular
  vec3 R = reflect(lightDir, N);
  float spec = pow(max(dot(V, R), 0.0), specularPower);
  vec3 specular = spec * sunColor;

  vec3 color = mix(absorptionColor, reflectionColor, fresnel);

  color += specular + transmission;

  // distance fade
  float fogFactor = clamp((dist - fogStart) / (fogEnd - fogStart), 0.0, 1.0);
  FragColor = vec4(color, mix(1.0, 0.0, fogFactor));

  float brightness = dot(FragColor.rgb, vec3(0.2126, 0.7152, 0.0722));
  if (brightness > threshold)
    BrightColor = vec4(FragColor.rgb * FragColor.a, 1.0);
  else
    BrightColor = vec4(0.0, 0.0, 0.0, 1.0);
}
