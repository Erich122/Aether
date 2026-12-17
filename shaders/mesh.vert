#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec2 texcoord;
out vec2 UV;
uniform mat4 vp, model, lightVP;
out vec3 P,N;
out vec4 shadowCoord;
void main(){
    vec4 p=model*vec4(position,1);
    UV=texcoord; P=p.xyz; N=transpose(inverse(mat3(model)))*normal;
    gl_Position=vp*p; shadowCoord=lightVP*p;
}
