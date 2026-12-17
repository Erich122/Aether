#version 330 core
in vec2 uv;
out vec4 color;
void main(){
    vec3 c=mix(vec3(.095,.135,.18),vec3(.027,.043,.071),smoothstep(.45,1.1,uv.y));
    c+=vec3(.055,.085,.11)*exp(-9.*dot(uv-.6,uv-.6));
    color=vec4(c,1);
}
