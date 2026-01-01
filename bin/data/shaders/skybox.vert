OF_GLSL_SHADER_HEADER

in vec4 position;
uniform mat4 modelViewProjectionMatrix;
uniform mat4 projectionMatrix;
uniform mat4 viewMatrix;

uniform bool bloom;

out vec3 oTexCoords;

void main() {
  oTexCoords = position.xyz;
  // removing the translation of the view matrix
  vec4 pos = projectionMatrix * mat4(mat3(viewMatrix)) * position;
  gl_Position = pos.xyww;
  // need to invert Y for OF coordinate system in order FBO to work
  if (bloom) {
    gl_Position.y = -gl_Position.y;
  }
}
