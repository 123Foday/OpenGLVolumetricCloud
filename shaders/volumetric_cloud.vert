#version 330 core

layout(location = 0) in vec3 position; // quad positions -1..1
layout(location = 1) in vec2 texCoord;
layout(location = 2) in vec3 normal; // unused but keep layout matching your mesh

out vec2 TexCoord;
out vec3 RayDir;

uniform mat4 inverseProjection; // set in main.cpp as "inverseProjection"
uniform mat4 inverseView;       // set in main.cpp as "inverseView"
uniform vec3 cameraPos;

void main()
{
    TexCoord = texCoord;

    // pass through position to clip space (already -1..1)
    gl_Position = vec4(position, 1.0);

    // Reconstruct a point on the near plane in view-space then transform to world
    vec4 clip = vec4(position.xy, -1.0, 1.0); // z = -1 near plane
    vec4 viewPos = inverseProjection * clip;
    viewPos /= viewPos.w;
    vec4 worldPos = inverseView * viewPos;

    RayDir = normalize(worldPos.xyz - cameraPos);
}