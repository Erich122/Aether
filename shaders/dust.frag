#version 330 core
in vec3 tint;
out vec4 color;
void main(){
    vec2 p=gl_PointCoord*2.-1.;
    float d=dot(p,p);color=vec4(tint*(exp(-6.*d)+.18*exp(-2.*d)),1);
}
