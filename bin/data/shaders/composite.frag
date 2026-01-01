OF_GLSL_SHADER_HEADER
out vec4 FragColor;

// avoid relying on vertex-provided texcoords for fullscreen composite
uniform sampler2D scene;
uniform sampler2D bloomBlur;

uniform float uSaturation = 1.0;
uniform float uContrast = 1.0;

// luminance coefficients
vec3 saturateColor(vec3 color, float saturation) {
  float l = dot(color, vec3(0.2126, 0.7152, 0.0722));
  return mix(vec3(l), color, saturation);
}

vec3 adjustContrast(vec3 color, float contrast)
{
  return (color - 0.5) * contrast + 0.5;
}

void main() {
  // scene is already tone mapped by the ocean shader
  vec2 sceneSize = vec2(textureSize(scene, 0));
  vec2 TexCoords = gl_FragCoord.xy / sceneSize;
  // FBO textures are vertically flipped for some reason, fix that here
  TexCoords.y = 1.0 - TexCoords.y;
  vec3 sceneColor = texture(scene, TexCoords).rgb;
  vec3 bloomColor = texture(bloomBlur, TexCoords).rgb;

  vec3 result = sceneColor + bloomColor;

  // apply saturation and contrast adjustments
  result = saturateColor(result, uSaturation);
  result = adjustContrast(result, uContrast);

  // simple clamp to avoid runaway values
  result = clamp(result, 0.0, 1.0);

  FragColor = vec4(result, 1.0);
}
