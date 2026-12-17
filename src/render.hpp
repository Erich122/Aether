#pragma once
#include "geometry.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <iomanip>
#include <algorithm>
struct Shader{
    GLuint id=0;
    void load(string name,string suffix=""){
        GLuint program=glCreateProgram();
        for(int stage=0;stage<2;stage++){
            std::ifstream in("shaders/"+name+(stage?".frag":".vert"));
            if(!in)throw std::runtime_error("Missing shader "+name);
            std::stringstream buffer;buffer<<in.rdbuf();string code=buffer.str();if(stage)code+="\n"+suffix;auto ptr=code.c_str();
            auto sh=glCreateShader(stage?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);
            glShaderSource(sh,1,&ptr,nullptr);glCompileShader(sh);
            GLint ok;glGetShaderiv(sh,GL_COMPILE_STATUS,&ok);
            char log[4096]={};
            if(!ok){glGetShaderInfoLog(sh,4095,nullptr,log);glDeleteShader(sh);glDeleteProgram(program);throw std::runtime_error(name+": "+log);}
            glAttachShader(program,sh);glDeleteShader(sh);
        }
        glLinkProgram(program);GLint ok;glGetProgramiv(program,GL_LINK_STATUS,&ok);
        if(!ok){char log[4096]={};glGetProgramInfoLog(program,4095,nullptr,log);glDeleteProgram(program);throw std::runtime_error(log);}
        if(id)glDeleteProgram(id);
        id=program;
    }
    void use(){glUseProgram(id);}
    GLint loc(const char* key){return glGetUniformLocation(id,key);}
    void set(const char* k,int v){glUniform1i(loc(k),v);}
    void set(const char* k,float v){glUniform1f(loc(k),v);}
    void set(const char* k,vec3 v){glUniform3fv(loc(k),1,value_ptr(v));}
    void set(const char* k,vec2 v){glUniform2fv(loc(k),1,value_ptr(v));}
    void set(const char* k,mat4 v){glUniformMatrix4fv(loc(k),1,GL_FALSE,value_ptr(v));}
};
struct Material{vec3 color;float metal,rough,glow=0;};
#include "assets.hpp"
#include "effects.hpp"
struct Part{int mesh,group;mat4 matrix;Material mat;Mesh* custom=nullptr;GLuint texture=0;};
struct Scene{
    Material mat{{.76f,.87f,.95f},.84f,.26f};
    float yaw=.42f,pitch=.27f,dist=8.23f,turn=.0f,tilt=0,zoom=1,angle=-.72f,strength=1.1f,reflect=.68f;
    bool animate=false,shadow=true,wire=false,visible[4]={true,true,true,true};
    string path;
    vector<Object> objects;
    float bloom=.88f,exposure=1.07f,vignette=.33f,density=520,time=0;
    bool particles=true;
    int selected=-1;
    vec3 offset{0};
};
mat4 pos(vec3 v){return translate(mat4(1),v);}
mat4 rot(float a,vec3 axis){return rotate(mat4(1),a,axis);}
mat4 sz(vec3 v){return scale(mat4(1),v);}
struct Renderer{
    Effects fx; Mesh meshes[7];Shader shader,depth,sky;
    GLuint target[2]{},tex[2]{},rb=0;
    int tris=0;vector<Part> parts;
    vec3 focus{0,1.93f,0},light,eye;
    mat4 lightVP,view;
    void init(){
        fx.init();shader.load("mesh");depth.load("depth");sky.load("sky");
        meshes[0].put(surface(64,36,0));meshes[1].put(surface(128,24,1,.053f));
        meshes[2].put(cylinder(96));meshes[3].put(surface(128,10,1,.009f));
        meshes[4].put(cylinder(4));
        Shape floor;vec3 u(0,1,0);
        quad(floor,{{-60,0,-60},u},{{-60,0,60},u},{{60,0,60},u},{{60,0,-60},u});
        meshes[5].put(floor);
        glGenFramebuffers(2,target);glGenTextures(2,tex);glGenRenderbuffers(1,&rb);
        for(int i=0;i<2;i++){
            int side=i?1024:2048;
            glBindFramebuffer(GL_FRAMEBUFFER,target[i]);glBindTexture(GL_TEXTURE_2D,tex[i]);
            glTexImage2D(GL_TEXTURE_2D,0,i?GL_RGB8:GL_DEPTH_COMPONENT24,side,side,0,i?GL_RGB:GL_DEPTH_COMPONENT,i?GL_UNSIGNED_BYTE:GL_FLOAT,nullptr);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,i?GL_LINEAR_MIPMAP_LINEAR:GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,i?GL_LINEAR:GL_NEAREST);
            for(auto k:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,k,GL_CLAMP_TO_EDGE);
            glFramebufferTexture2D(GL_FRAMEBUFFER,i?GL_COLOR_ATTACHMENT0:GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,tex[i],0);
            if(i){
                glGenerateMipmap(GL_TEXTURE_2D);glBindRenderbuffer(GL_RENDERBUFFER,rb);
                glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,side,side);
                glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,rb);
            }else {glDrawBuffer(GL_NONE);glReadBuffer(GL_NONE);}
            if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw std::runtime_error("Framebuffer incomplete");
        }
        glBindFramebuffer(GL_FRAMEBUFFER,0);
    }
    void compose(const Scene& s){
        parts.clear();tris=0;
        Material dark{{.17,.22,.29},.76,.29},bronze{{.93,.48,.19},.82,.26},
          hot{{1,.36,.065},.05,.26,3.8},cyan{{.24,.92,.89},.2,.2,2};
        vec3 X(1,0,0),Y(0,1,0),Z(0,0,1);
        auto add=[&](int mesh,int group,mat4 m,Material material){
            if(!s.visible[group])return;
            parts.push_back({mesh,group,m,material});tris+=meshes[mesh].size/3;
        };
        focus=vec3(0,1.93f,0)+s.offset;
        mat4 pivot=pos(focus)*rot(s.turn,Y)*rot(s.tilt,X)*sz(vec3(s.zoom));
        if(!s.path.empty())add(6,0,pivot,s.mat);
        else {
            // Machined gimbal: three independently tilted rings and a radiant core.
            for(int i=0;i<3;i++){
                float r=1.49f-.283f*i;
                mat4 frame=pivot*rot(i==0?-.3f:i==1?.69f:-.93f,Y)*rot(1.37f-i*.39f,X)*rot(i*.45f,Z);
                add(1,0,frame*sz(vec3(r)),i==1?bronze:s.mat);
                for(float h:{-.046f,.046f})
                    add(3,0,frame*pos(Y*h*r)*sz(vec3(r*1.03f)),i==1?hot:dark);
                add(3,0,frame*sz(vec3(r*.944f)),i==1?hot:cyan);
                for(int j=0;j<4;j++){
                    mat4 m=frame*rot(j*tau/4+.18f*i,Y)*pos(X*r);
                    add(2,0,m*sz(vec3(.104,.103,.104)),dark);
                    add(2,0,m*sz(vec3(.06,.109,.06)),i==1?hot:bronze);
                }
            }
            add(0,1,pivot*sz(vec3(.45f)),hot);
            for(int i=-3;i<=3;i++){
                float y=i*.123f;
                add(2,1,pivot*pos(Y*y)*sz(vec3(sqrt(.225f-y*y),.038f,sqrt(.225f-y*y))),dark);
            }
            for(int i=0;i<3;i++){
                mat4 m=pivot*rot(tau*i/3+.3f,Y)*pos(X*1.83f);
                add(0,1,m*sz(vec3(i==0?.134f:.088f)),i==1?hot:bronze);
            }
            add(3,1,pivot*sz(vec3(1.83f)),bronze);
        }
        auto disc=[&](float y,float h,float r,Material a){add(2,2,pos(Y*y)*sz(vec3(r,h,r)),a);};
        disc(.075,.075,1.42,dark);disc(.155,.012,1.36,cyan);disc(.21,.045,1.31,dark);
        disc(.265,.016,1.22,bronze);disc(.299,.021,1.19,dark);
        add(3,2,pos(Y*.324f)*sz(vec3(.83)),hot);
        add(3,2,pos(Y*.324f)*sz(vec3(.58)),bronze);
        for(int i=0;i<48;i++)
            add(4,2,rot(tau*i/48,Y)*pos(vec3(1.067,.323,0))*sz(vec3(i%4?.043:.078,.004,.014)),i%4?bronze:cyan);
        for(auto& obj:s.objects)if(obj.visible){
            auto transform=pos(obj.xyz)*rot(obj.yaw,Y)*rot(obj.tilt,X)*sz(vec3(obj.scale));
            for(auto& part:obj.chunks){
                auto m=obj.mat;
                auto image=obj.overrideMap?obj.overrideMap:part->image;
                m.color*=part->tint;
                parts.push_back({0,4,transform,m,&part->mesh,image?image->id:0});
                tris+=part->mesh.size/3;
            }
        }
        add(5,3,mat4(1),{{.22,.25,.3},.28,.6});
    }
    void draw(Scene& s,int x,int y,int w,int h){
        compose(s);
        vec3 center(0,1.54,0),up(0,1,0);
        light=normalize(vec3(sin(s.angle),1.25,cos(s.angle)));
        eye=center+s.dist*vec3(sin(s.yaw)*cos(s.pitch),sin(s.pitch),cos(s.yaw)*cos(s.pitch));
        view=perspective(2.f*atan(tan(radians(18.f))*max(1.f,float(h)/float(w))),float(w)/h,.08f,120.f)*lookAt(eye,center,up);
        lightVP=ortho(-4.f,4.f,-4.f,4.f,.1f,22.f)*lookAt(center+light*9.f,center,up);
        glEnable(GL_DEPTH_TEST);
        if(s.shadow){
            glBindFramebuffer(GL_FRAMEBUFFER,target[0]);glViewport(0,0,2048,2048);glClear(GL_DEPTH_BUFFER_BIT);
            depth.use();depth.set("vp",lightVP);
            for(auto& p:parts)if(p.group!=3){depth.set("model",p.matrix);(p.custom?*p.custom:meshes[p.mesh]).draw();}
        }
        shader.use();shader.set("lightVP",lightVP);shader.set("lightDir",light);
        shader.set("power",s.strength);shader.set("shadows",int(s.shadow));
        shader.set("resolution",vec2(w,h));shader.set("origin",vec2(x,y));
        shader.set("core",s.path.empty()&&s.visible[1]?focus:vec3(0));
        shader.set("reflection",s.reflect);shader.set("depthTex",0);shader.set("mirrorTex",1);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,tex[0]);
        glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,0);
        for(int pass=0;pass<2;pass++){
            if(!pass){
                if(!s.visible[3]||s.reflect==0||s.wire)continue;
                glBindFramebuffer(GL_FRAMEBUFFER,target[1]);glViewport(0,0,1024,1024);
                glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            }else{
                glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(x,y,w,h);
                glClearColor(.04,.05,.07,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                glDisable(GL_DEPTH_TEST);sky.use();glBindVertexArray(meshes[0].vao);glDrawArrays(GL_TRIANGLES,0,3);
                glEnable(GL_DEPTH_TEST);glBindTexture(GL_TEXTURE_2D,tex[1]);
            }
            shader.use();shader.set("vp",pass?view:view*sz(vec3(1,-1,1)));
            shader.set("eye",pass?eye:eye*vec3(1,-1,1));shader.set("wire",int(s.wire));
            if(s.wire)glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);
            for(auto& p:parts){
                if(p.group==3&&(!pass||s.wire))continue;
                shader.set("model",p.matrix);shader.set("albedo",p.mat.color);
                shader.set("metal",p.mat.metal);shader.set("rough",p.mat.rough);shader.set("glow",p.mat.glow);
                shader.set("diffuseMap",2);shader.set("hasMap",int(p.texture!=0));
                glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,p.texture);glActiveTexture(GL_TEXTURE1);
                shader.set("floorMode",int(p.group==3));(p.custom?*p.custom:meshes[p.mesh]).draw();
            }
            glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
            if(!pass){glBindFramebuffer(GL_FRAMEBUFFER,0);glBindTexture(GL_TEXTURE_2D,tex[1]);glGenerateMipmap(GL_TEXTURE_2D);}
        }
        fx.draw(view,x,y,w,h,s.time,s.particles&&!s.wire?int(s.density):0,s.wire?0.f:s.bloom,s.exposure,s.vignette);
    }
    void release(){
        fx.release();for(auto& m:meshes)m.clear();
        for(auto id:{shader.id,sky.id,depth.id})glDeleteProgram(id);
        glDeleteTextures(2,tex);glDeleteFramebuffers(2,target);glDeleteRenderbuffers(1,&rb);
    }
};


