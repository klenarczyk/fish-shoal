#version 330 core

layout(location = 0) in vec2 aLocalPosition;
layout(location = 1) in vec3 aPosition;
layout(location = 2) in vec3 aVelocity;
layout(location = 3) in int aType;

uniform mat4 uView;
uniform mat4 uProjection;

out vec3 vColor;

vec3 GetFishColor(int fishType)
{
    if (fishType == 0) return vec3(0.25, 0.85, 1.0); // Cyan
    if (fishType == 1) return vec3(0.55, 1.0, 0.4);  // Orange
    if (fishType == 2) return vec3(1.0, 0.55, 0.2);  // Green
    return vec3(1.0, 1.0, 1.0);
}

void main()
{
    vec3 forward = (length(aVelocity) > 1e-5) ? normalize(aVelocity) : vec3(1.0, 0.0, 0.0);

    vec3 worldUp = (abs(dot(forward, vec3(0.0, 1.0, 0.0))) < 0.99)
        ? vec3(0.0, 1.0, 0.0)
        : vec3(1.0, 0.0, 0.0);

    vec3 right = normalize(cross(forward, worldUp));

    vec3 worldPos = aPosition + forward * aLocalPosition.x + right * aLocalPosition.y;

    gl_Position = uProjection * uView * vec4(worldPos, 1.0);
    vColor = GetFishColor(aType);
}