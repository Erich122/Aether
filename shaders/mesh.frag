#version 330 core
in vec3 P,N;
in vec2 UV;
uniform sampler2D diffuseMap;
uniform int hasMap;
in vec4 shadowCoord;
out vec4 color;
uniform vec3 eye,albedo,lightDir,core;
uniform float metal,rough,glow,power,reflection;
uniform int floorMode,shadows,wire;
uniform sampler2D depthTex,mirrorTex;
uniform vec2 origin,resolution;
const float PI=3.141593;
float visibility(vec3 n){
    if(shadows==0)return 1.;
    vec3 q=shadowCoord.xyz/shadowCoord.w*.5+.5;
    if(any(greaterThan(abs(q-.5),vec3(.5))))return 1.;
    float v=0., bias=max(.00025,.001*(1.-dot(n,lightDir)));
    for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++)
        v+=step(q.z-bias,texture(depthTex,q.xy+vec2(x,y)*1.6/2048.).r);
    return v/9.;
}
vec3 environment(vec3 r,float blur){
    float t=smoothstep(-.4,.85,r.y);
    vec3 env=mix(vec3(.035,.045,.06),vec3(.28,.39,.5),t);
    vec3 a=normalize(vec3(-.85,.48,.2)),b=normalize(vec3(.6,.4,-.8));
    env+=vec3(.68,.87,1.)*4.*pow(max(0.,dot(a,r)),mix(75.,4.,blur));
    env+=vec3(1.,.51,.22)*2.4*pow(max(0.,dot(b,r)),mix(85.,5.,blur));
    env+=vec3(.9,1.,1.)*1.5*smoothstep(.94-blur*.3,1.,r.y);
    return env;
}
vec3 brdf(vec3 n,vec3 v,vec3 l,vec3 light,vec3 base,vec3 f0){
    vec3 h=normalize(l+v);
    float nl=max(dot(n,l),0.),nv=max(dot(n,v),.001),nh=max(dot(n,h),0.);
    float a=max(.003,rough*rough),k=(rough+1.)*(rough+1.)/8.;
    float d=a*a/(PI*pow(nh*nh*(a*a-1.)+1.,2.));
    float g=1./(4.*mix(nv,1.,k)*mix(nl,1.,k));
    vec3 f=f0+(1.-f0)*pow(1.-clamp(dot(h,v),0.,1.),5.);
    return ((1.-f)*(1.-metal)*base/PI+d*g*f)*nl*light;
}
void main(){
    if(wire==1){color=vec4(.45,.91,.85,1);return;}
    vec3 n=normalize(N),v=normalize(eye-P);
    if(dot(n,v)<0.)n=-n;
    float nv=max(dot(n,v),0.);
    vec3 base=pow(albedo,vec3(2.2))*(hasMap==1?texture(diffuseMap,UV).rgb:vec3(1)),f0=mix(vec3(.04),base,metal);
    vec3 r=reflect(-v,n);
    float vis=visibility(n);
    vec3 c=brdf(n,v,lightDir,vec3(4.6,5.1,5.8)*power*vis,base,f0);
    c+=brdf(n,v,normalize(vec3(.5,.4,-1)),vec3(3.9,1.7,.6),base,f0);
    vec3 delta=core-P;
    c+=brdf(n,v,normalize(delta),vec3(1.,.19,.022)*core.y*1.4/(.18+dot(delta,delta)),base,f0);
    c+=base*(.09+.19*max(0.,n.y))*(1.-metal);
    c+=environment(r,rough)*(f0+(1.-f0)*pow(1.-nv,5.))*(1.-rough*.7);
    c+=base*glow;
    c=pow(c/(1.+c),vec3(1./2.2));
    if(floorMode>0){
        vec2 uv=P.xz;
        vec2 g=abs(fract(uv-.5)-.5)/max(fwidth(uv),vec2(.0001));
        float lines=(1.-min(min(g.x,g.y),1.))*exp(-length(uv)*.135);
        float ao=1.-.72*exp(-dot(uv,uv)*.41);
        c=c*.54*ao+vec3(.096,.126,.159)*lines;
        vec2 q=(gl_FragCoord.xy-origin)/resolution;
        
        vec3 refl=textureLod(mirrorTex,q,1.5+rough*2.).rgb;
        c+=refl*reflection*exp(-length(uv)*.32);
        vec3 mist=mix(vec3(.095,.135,.18),vec3(.027,.043,.071),smoothstep(.45,1.1,q.y));
        mist+=vec3(.055,.085,.11)*exp(-9.*dot(q-.6,q-.6));
        c=mix(c,mist,smoothstep(3.,19.,length(uv)));
    }
    color=vec4(c,1);
}


