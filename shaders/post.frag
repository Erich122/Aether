#version 330 core
in vec2 uv;
out vec4 color;
uniform sampler2D frameTex,brightTex;
uniform float time,bloom,exposure,vignette;
uniform int extractPass;
vec3 shade(vec3 c,vec2 p,float t);
vec3 halo(float level){
    vec2 d=0.46/vec2(textureSize(brightTex,int(level)));
    return (textureLod(brightTex,uv+d,level).rgb+textureLod(brightTex,uv-d,level).rgb+
            textureLod(brightTex,uv+d*vec2(-1,1),level).rgb+textureLod(brightTex,uv+d*vec2(1,-1),level).rgb)*.25;
}
void main(){
    vec3 c=texture(frameTex,uv).rgb;
    if(extractPass==1){
        float peak=max(max(c.r,c.g),c.b);
        color=vec4(c*smoothstep(.72,.96,peak),1);
        return;
    }
    c+=bloom*(halo(2.)*.46+halo(4.)*.83+halo(5.)*.91);
    c*=exposure*(1.-vignette*smoothstep(.18,.75,length(uv-.5)));
    color=vec4(clamp(shade(c,uv,time),0.,1.),1.);
}
