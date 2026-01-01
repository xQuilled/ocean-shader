#version 150

in vec4 position;
in vec2 texcoord;
out vec2 TexCoords;
uniform mat4 modelViewProjectionMatrix;

void main() {
    TexCoords = texcoord;
    gl_Position = modelViewProjectionMatrix * position;
}
