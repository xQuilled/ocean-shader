OF_GLSL_SHADER_HEADER

uniform mat4 world;
uniform mat4 view;
uniform mat4 projection;
uniform float time;

uniform bool bloom;

const int NUM_WAVES = 6;

uniform vec2 uDirection[NUM_WAVES]; // wave direction (not normalized)
uniform float uSpeed[NUM_WAVES];
uniform float uSteepness[NUM_WAVES];
uniform float uAmplitude[NUM_WAVES];
uniform float uWavelength[NUM_WAVES];

in vec4 position;
// in vec3 normal;
in vec2 texcoord;

out vec3 FragPos;
out vec3 Normal;
out vec3 Tangent;
out vec3 Bitangent;
out vec2 vTexCoord;

// Gerstner wave displacement and derivative accumulation
void gerstnerWave(vec3 pos, vec2 D, float speed, float steepness, float amplitude, float wavelength, float time, inout vec3 disp, inout vec3 dPosdx, inout vec3 dPosdz) {
  D = normalize(D);

  float k = 2.0 * 3.141592 / wavelength; // wave number
  float w = sqrt(9.81 * k); // deep water dispersion (optional)
  float phase = k * dot(D, pos.xz) + (speed * time);

  float s = steepness * amplitude;

  float cosP = cos(phase);
  float sinP = sin(phase);

  // displacement
  disp.x += D.x * s * cosP;
  disp.z += D.y * s * cosP;
  disp.y += amplitude * sinP;

  // partial derivatives needed for normals
  float dphasedx = k * D.x;
  float dphasedz = k * D.y;

  dPosdx.x += -D.x * s * sinP * dphasedx;
  dPosdx.z += -D.y * s * sinP * dphasedx;
  dPosdx.y += amplitude * cosP * dphasedx;

  dPosdz.x += -D.x * s * sinP * dphasedz;
  dPosdz.z += -D.y * s * sinP * dphasedz;
  dPosdz.y += amplitude * cosP * dphasedz;
}

void main() {
  vec3 worldPos = (world * position).xyz;

  vec3 disp = vec3(0.0);

  // Derivatives of displaced position wrt original x,z
  vec3 dPosdx = vec3(1.0, 0.0, 0.0);
  vec3 dPosdz = vec3(0.0, 0.0, 1.0);

  // accumulate waves
  for (int i = 0; i < NUM_WAVES; i++) {
    gerstnerWave(worldPos, uDirection[i], uSpeed[i], uSteepness[i], uAmplitude[i], uWavelength[i], time, disp, dPosdx, dPosdz);
  }

  vec3 finalPos = worldPos + disp;

  // compute correct normal
  vec3 N = normalize(cross(dPosdz, dPosdx));

  // Tangent
  vec3 T = normalize(dPosdx);

  FragPos = finalPos;
  Normal = N;
  Tangent = T;
  Bitangent = cross(N, T);
  vTexCoord = texcoord;

  gl_Position = projection * view * vec4(finalPos, 1.0);
  // need to invert Y for OF coordinate system in order FBO to work
  if (bloom) {
    gl_Position.y = -gl_Position.y;
  }
}
