#version 330 core

in vec4 al_pos;
in vec4 al_color;
in vec3 al_user_attr_0;  // Normal (ALLEGRO_PRIM_USER_ATTR + 0)

out vec3 FragPos;
out vec3 LocalPos;
out vec3 Normal;
out vec4 VertColor;

uniform mat4 al_projview_matrix;
uniform mat4 model;
uniform vec3 tint;  // multiplies the vertex color (white = unchanged)

void main() {
    LocalPos = al_pos.xyz;
    FragPos = vec3(model * al_pos);
    Normal = mat3(transpose(inverse(model))) * al_user_attr_0;
    VertColor = vec4(al_color.rgb * tint, al_color.a);
    
    gl_Position = al_projview_matrix * al_pos;
}
