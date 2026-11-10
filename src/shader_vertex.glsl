#version 330 core

layout (location = 0) in vec4 model_coefficients;
layout (location = 1) in vec4 normal_coefficients;
layout (location = 2) in vec2 texture_coefficients;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec4 position_world;
out vec4 position_model;
out vec4 normal;
out vec2 texcoords;
out vec3 gouraud_color;

void main()
{
    gl_Position = projection * view * model * model_coefficients;
    position_world = model * model_coefficients;
    position_model = model_coefficients;

    normal = inverse(transpose(model)) * normal_coefficients;
    normal.w = 0.0;

    texcoords = texture_coefficients;

    // Iluminação Difusa de Lambert por vértice (Interpolação de Gouraud para superfícies foscas)
    vec4 light_pos = vec4(0.0, 2.8, 0.0, 1.0);
    vec4 n = normalize(normal);
    vec4 l = normalize(light_pos - position_world);
    float lambert = max(0.0, dot(n, l));
    gouraud_color = vec3(0.18 + 0.82 * lambert);
}