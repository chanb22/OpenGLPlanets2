#version 330 core

layout (location = 0) in vec3 position;
layout (location = 1) in vec2 texture;
layout (location = 2) in vec3 norm;

out vec2 textureCoordinates;
out vec3 fragmentPositions;
out vec3 normals;

uniform mat4 transform;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * transform * vec4(position, 1.0f);
    fragmentPositions = vec3(transform * vec4(position, 1.0));
    normals = mat3(transpose(inverse(transform))) * norm;
    textureCoordinates = vec2(texture.x, texture.y);
}
