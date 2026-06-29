#version 400 core
in vec2 fragTexCoord;
out vec4 outColor;

uniform sampler2D texSampler;

void main() {
    outColor = texture(texSampler, fragTexCoord);
}