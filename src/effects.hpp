#pragma once
constexpr const char* originalShader=R"(vec3 shade(vec3 c, vec2 p, float t) {
    return c;
})";
struct Effects{
    Shader dust,post;
    GLuint fbo[2]{},images[2]{},vao=0;
    int width=0,height=0;
    void init(){
        dust.load("dust");post.load("post",originalShader);
        glGenVertexArrays(1,&vao);glGenFramebuffers(2,fbo);glGenTextures(2,images);
    }
    void allocate(int w,int h){
        if(w==width&&h==height)return;
        width=w;height=h;
        for(int i=0;i<2;i++){
            glBindFramebuffer(GL_FRAMEBUFFER,fbo[i]);glBindTexture(GL_TEXTURE_2D,images[i]);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,i?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR);
            for(auto axis:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,axis,GL_CLAMP_TO_EDGE);
            if(i)glGenerateMipmap(GL_TEXTURE_2D);
            glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,images[i],0);
            if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw std::runtime_error("Post target incomplete");
        }
        glBindFramebuffer(GL_FRAMEBUFFER,0);
    }
    void draw(mat4 vp,int x,int y,int w,int h,float time,int count,float glow,float exposure,float fade){
        glBindVertexArray(vao);
        if(count>0){
            glEnable(GL_PROGRAM_POINT_SIZE);glEnable(GL_BLEND);
            glBlendFunc(GL_ONE,GL_ONE);glDepthMask(GL_FALSE);
            dust.use();dust.set("vp",vp);dust.set("time",time);
            glDrawArrays(GL_POINTS,0,count);
            glDepthMask(GL_TRUE);glDisable(GL_BLEND);glDisable(GL_PROGRAM_POINT_SIZE);
        }
        glDisable(GL_DEPTH_TEST);glActiveTexture(GL_TEXTURE0);allocate(w,h);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[0]);
        glBlitFramebuffer(x,y,x+w,y+h,0,0,w,h,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);glViewport(0,0,w,h);
        glBindTexture(GL_TEXTURE_2D,images[0]);glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,0);
        post.use();post.set("frameTex",0);post.set("brightTex",1);post.set("extractPass",1);
        post.set("time",time);post.set("bloom",glow);post.set("exposure",exposure);post.set("vignette",fade);
        glDrawArrays(GL_TRIANGLES,0,3);
        glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(x,y,w,h);
        glBindTexture(GL_TEXTURE_2D,images[1]);glGenerateMipmap(GL_TEXTURE_2D);
        post.set("extractPass",0);glDrawArrays(GL_TRIANGLES,0,3);glActiveTexture(GL_TEXTURE0);
    }
    void release(){
        glDeleteTextures(2,images);glDeleteFramebuffers(2,fbo);glDeleteVertexArrays(1,&vao);
        glDeleteProgram(post.id);glDeleteProgram(dust.id);
    }
};
