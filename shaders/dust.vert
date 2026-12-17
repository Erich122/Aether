#version 330 core
uniform mat4 vp;
uniform float time;
out vec3 tint;
float hash(float n){return fract(sin(n*37.51)*20517.33);}
void main(){
    float i=float(gl_VertexID)+1.;
    float t=fract(hash(i)+time*(.023+.036*hash(i+3.4)));
    float a=6.283*hash(i+2.7)+.21*time+.55*sin(6.283*t);
    float r=1.48+hash(i+8.9)*2.65;
    vec3 p=vec3(cos(a)*r,t*5.2,sin(a)*r);
    gl_Position=vp*vec4(p,1.);
    gl_PointSize=clamp((8.+40.*pow(hash(i+5.1),3.))/gl_Position.w,1.8,13.);
    tint=mix(vec3(.12,.79,.92),vec3(1.,.51,.12),step(.58,hash(i+9.)))*
         sin(t*3.14159)*(.37+.62*hash(i+2.));
}
