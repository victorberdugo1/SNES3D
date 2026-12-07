#include "renderer/Shaders.h"

const char* const kLitVertexShader = R"(#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;
uniform mat4 mvp;
uniform mat4 matModel;
out vec2 fragTexCoord;
out vec3 fragNormal;
out vec3 fragPos;
void main()
{
    fragTexCoord = vertexTexCoord;
    fragNormal = normalize(vec3(matModel * vec4(vertexNormal, 0.0)));
    fragPos = vec3(matModel * vec4(vertexPosition, 1.0));
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)";

const char* const kLitFragmentShader = R"(#version 330
in vec2 fragTexCoord;
in vec3 fragNormal;
in vec3 fragPos;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec3 lightDir;
uniform float ambient;
uniform float lighting;
uniform vec3 viewPos;
uniform vec3 fogColor;
uniform float fogDensity;
out vec4 finalColor;
void main()
{
    vec4 texel = texture(texture0, fragTexCoord);
    if (texel.a < 0.5)
        discard;
    float diffuse = max(dot(normalize(fragNormal), -lightDir), 0.0);
    float shade = mix(1.0, ambient + (1.0 - ambient) * diffuse, lighting);
    vec3 color = texel.rgb * colDiffuse.rgb * shade;
    float fog = clamp(exp(-fogDensity * length(viewPos - fragPos)), 0.0, 1.0);
    finalColor = vec4(mix(fogColor, color, fog), 1.0);
}
)";

const char* const kCutoutFragmentShader = R"(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
out vec4 finalColor;
void main()
{
    vec4 texel = texture(texture0, fragTexCoord);
    if (texel.a < 0.5)
        discard;
    finalColor = texel * colDiffuse * fragColor;
}
)";
