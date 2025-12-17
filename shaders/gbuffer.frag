#version 330

in vec2 TexCoord;
in vec3 FragPos;
in vec3 Normal;

layout (location = 0) out vec3 gPosition;
layout (location = 1) out vec3 gNormal;

void main()
{
    gPosition = FragPos;
    gNormal = normalize(Normal);
}

