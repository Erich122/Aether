#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define GLFW_INCLUDE_NONE
#include "gl.h"
#include <GLFW/glfw3.h>
#include "render.hpp"
#include <windows.h>
#include <commdlg.h>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "stb_image_write.h"
#include <cstdio>
namespace ui=ImGui;
using V=ImVec2;
using C=ImU32;
C rgb(int r,int g,int b,int a=255){return IM_COL32(r,g,b,a);}
const C bg=rgb(19,22,28),line=rgb(47,52,62),white=rgb(232,237,245),muted=rgb(150,162,181),
mint=rgb(101,228,203),sun=rgb(255,154,87),black=rgb(8,28,30),raised=rgb(34,40,49);
ImFont *regular,*bold,*mono;
ImDrawList* dl;
Renderer engine;
Scene scene;
float W,H,leftBar=222,rightBar=280,topBar=62,bottomBar=35;
bool solo=false,capture=false,orbit=false;
int active=-1;
string message;double until=0;
void notify(string text){message=text;until=glfwGetTime()+3;}
string number(float n,int d=2){std::ostringstream o;o<<std::fixed<<std::setprecision(d)<<n;return o.str();}
void text(float x,float y,const string& t,C col=white,float size=15,ImFont* f=nullptr){
    dl->AddText(f?f:regular,size,V(round(x),round(y)),col,t.c_str());
}
void box(float x,float y,float w,float h,C c,float r=0){dl->AddRectFilled({x,y},{x+w,y+h},c,r);}
void rule(float x,float y,float x2,float y2,C c=line,float thick=1){dl->AddLine({x,y},{x2,y2},c,thick);}
bool hover(float x,float y,float w,float h){
    auto p=ui::GetIO().MousePos;
    return p.x>=x&&p.y>=y&&p.x<x+w&&p.y<y+h;
}
bool click(float x,float y,float w,float h){
    if(!hover(x,y,w,h))return false;
    ui::SetMouseCursor(ImGuiMouseCursor_Hand);return ui::IsMouseClicked(0);
}
bool button(float x,float y,float w,string t,bool selected=false){
    bool over=hover(x,y,w,32);
    box(x,y,w,32,selected?(over?rgb(149,249,230):mint):(over?rgb(56,65,78):raised),6);
    float width=bold->CalcTextSizeA(15,w,0,t.c_str()).x;
    text(x+(w-width)*.5f,y+7,t,selected?black:white,15,bold);
    return click(x,y,w,32);
}
void section(float x,float y,string t){text(x,y,t,muted,13,mono);}
void slider(int id,float x,float y,string label,float& value,float lo,float hi){
    float width=rightBar-44;
    text(x,y,label,white,15);
    string v=number(value);text(x+width-v.size()*8,y,v,mint,14,mono);
    if(click(x-4,y+17,width+8,22))active=id;
    if(active==id)value=lo+(hi-lo)*clamp((ui::GetIO().MousePos.x-x)/width,0.f,1.f);
    float px=x+width*(value-lo)/(hi-lo);
    box(x,y+26,width,4,line,2);box(x,y+26,px-x,4,mint,2);
    dl->AddCircleFilled({px,y+28},5,white);
}
void toggle(float x,float y,string label,bool& on){
    if(click(x,y,rightBar-44,26))on=!on;
    text(x,y+3,label);
    float end=x+rightBar-44;
    box(end-32,y+4,32,18,on?mint:line,9);
    dl->AddCircleFilled({end-(on?9:23),y+13},6,on?black:white);
}
void resetCamera(){scene.yaw=.42f;scene.pitch=.27f;scene.dist=8.23f;}
#include "studio.hpp"
string choose(bool save,bool obj=false,bool image=false){
    char file[4096]={};
    OPENFILENAMEA of{};of.lStructSize=sizeof(of);of.lpstrFile=file;of.nMaxFile=sizeof(file);
    of.lpstrFilter=image?"PNG or JPEG\0*.png;*.jpg;*.jpeg\0\0":obj?"3D model (glTF, GLB, OBJ)\0*.obj;*.glb;*.gltf\0\0":"Aether scene\0*.aether\0\0";
    of.lpstrDefExt=image?"png":obj?"obj":"aether";
    of.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(save?GetSaveFileNameA(&of):GetOpenFileNameA(&of))return file;
    return {};
}
void saveScene(const string& path){
    std::ofstream out(path);
    auto& a=scene;
    out<<"AETHER2 "<<std::quoted(a.path)<<' '<<a.yaw<<' '<<a.pitch<<' '<<a.dist<<' '<<a.turn<<' '<<a.tilt<<' '<<a.zoom<<' '
       <<a.angle<<' '<<a.strength<<' '<<a.reflect<<' '<<a.mat.color.r<<' '<<a.mat.color.g<<' '<<a.mat.color.b<<' '
       <<a.mat.metal<<' '<<a.mat.rough<<' '<<a.shadow<<' '<<a.wire<<' '<<a.animate;
    for(bool b:a.visible)out<<' '<<b;
    persistObjects(out,a);
    out.flush();if(!out)throw std::runtime_error("Cannot save scene");
    notify("Scene saved");
}
void loadScene(const string& path,bool obj){
    Scene a;
    if(obj){
        appendObject(readObject(path),true);notify("Model added");return;
    }
    else {
        std::ifstream in(path);string key;
        in>>key>>std::quoted(a.path)>>a.yaw>>a.pitch>>a.dist>>a.turn>>a.tilt>>a.zoom>>a.angle>>a.strength
          >>a.reflect>>a.mat.color.r>>a.mat.color.g>>a.mat.color.b>>a.mat.metal>>a.mat.rough>>a.shadow>>a.wire>>a.animate;
        for(auto& b:a.visible)in>>b;
        if(key=="AETHER2")parseObjects(in,a);
        if(!in||(key!="AETHER1"&&key!="AETHER2")||a.zoom<.2f||a.zoom>1.5f||a.dist<2||a.dist>25||a.mat.rough<.02f)
            throw std::runtime_error("Invalid scene");
    }
    if(!a.path.empty()){
        if(!a.objects.empty())throw std::runtime_error("Invalid mixed legacy scene");
        auto legacy=readObject(a.path);
        legacy.xyz+=a.offset;legacy.xyz.y+=.05f;legacy.yaw=a.turn;legacy.tilt=a.tilt;
        legacy.scale=a.zoom;legacy.mat=a.mat;legacy.visible=a.visible[0];
        a.objects.push_back(std::move(legacy));a.path.clear();a.selected=0;a.visible[0]=a.visible[1]=false;
    }
    scene=a;notify(obj?"OBJ loaded":"Scene loaded");
}
void browse(int mode){
    string file=choose(mode==1,mode==2);if(file.empty())return;
    if(mode==1)saveScene(file);else loadScene(file,mode==2);
}
void input(){
    auto& io=ui::GetIO();
    scene.time+=min(.05f,io.DeltaTime);
    if(editing){
        orbit=false;active=-1;
        if(ui::IsKeyPressed(ImGuiKey_Escape,false))editing=false;
        return;
    }
    if(!ui::IsMouseDown(0)){active=-1;orbit=false;}
    if(ui::IsKeyPressed(ImGuiKey_Space,false))scene.animate=!scene.animate;
    if(ui::IsKeyPressed(ImGuiKey_F,false))resetCamera();
    if(ui::IsKeyPressed(ImGuiKey_W,false))scene.wire=!scene.wire;
    if(ui::IsKeyPressed(ImGuiKey_Tab,false))solo=!solo;
    if(ui::IsKeyPressed(ImGuiKey_F12,false))capture=true;
    if(ui::IsKeyPressed(ImGuiKey_Escape,false))solo=false;
    if(io.KeyCtrl&&ui::IsKeyPressed(ImGuiKey_S,false))browse(1);
    if(io.KeyCtrl&&ui::IsKeyPressed(ImGuiKey_O,false))browse(0);
    if(io.KeyCtrl&&ui::IsKeyPressed(ImGuiKey_I,false))browse(2);
    bool inside=solo||hover(leftBar,topBar+52,W-leftBar-rightBar,H-topBar-bottomBar-52);
    if(inside){
        if(ui::IsMouseClicked(0))orbit=true;
        scene.dist=clamp(scene.dist*exp(-io.MouseWheel*.11f),3.7f,18.f);
    }
    if(orbit&&ui::IsMouseDragging(0)){
        scene.yaw-=io.MouseDelta.x*.008f;
        scene.pitch=clamp(scene.pitch+io.MouseDelta.y*.007f,-.05f,1.42f);
    }
    if(scene.animate){
        float& yaw=selection()?selection()->yaw:scene.turn;
        yaw=std::remainder(yaw+min(io.DeltaTime,.05f)*.38f,tau);
    }
}
void panels(){
    float R=W-rightBar;
    box(0,0,W,topBar,bg);box(0,topBar,leftBar,H-topBar,bg);box(R,topBar,rightBar,H-topBar,bg);
    box(0,H-bottomBar,W,bottomBar,rgb(14,17,22));
    rule(0,topBar,W,topBar);rule(leftBar,topBar,leftBar,H-bottomBar);rule(R,topBar,R,H-bottomBar);
    rule(0,H-bottomBar,W,H-bottomBar);
    // Prismatic A mark
    dl->AddTriangleFilled({19,44},{33,16},{39,27},mint);
    dl->AddTriangleFilled({29,44},{41,29},{49,44},rgb(78,162,244));
    text(60,17,"AETHER",white,23,bold);
    rule(166,17,166,45);
    text(187,21,scene.objects.empty()?"Orbital Study":"Model Studio",muted,16,bold);
    if(button(W-465,15,84,"Open"))browse(0);
    if(button(W-372,15,84,"Save"))browse(1);
    if(button(W-279,15,121,"+  Import 3D"))browse(2);
    if(button(W-149,15,129,"Export PNG",true))capture=true;
    sceneList();
    float x=R+22;
    if(button(x,79,115,"Inspector",page==0))page=0;
    if(button(x+121,79,115,"Effects",page==1))page=1;
    if(page==1)effectsPanel(x);
    else {
    auto o=selection();
    auto& material=o?o->mat:scene.mat;
    auto& move=o?o->xyz:scene.offset;
    section(x,128,"MATERIAL");
    Material choices[]={{{.76,.87,.95},.84,.26},{{1,.55,.27},.87,.28},{{.23,.86,.75},.46,.21},{{.94,.94,.88},.1,.38},{{.24,.27,.33},.77,.22}};
    string titles[]={"Titanium","Copper","Jade","Porcelain","Graphite"};
    string current="Custom";
    for(int i=0;i<5;i++){
        float cx=x+20+49*i;
        if(click(cx-19,151,38,38))material=choices[i];
        auto col=choices[i].color;
        if(distance(col,material.color)<.002f){current=titles[i];dl->AddCircle({cx,171},20,mint,36,2);}
        for(int j=16;j>0;j--){
            float k=.45f+.62f*(16-j)/16.f;
            dl->AddCircleFilled({cx-(16-j)*.26f,171-(16-j)*.42f},j,rgb(min(255,int(255*col.r*k)),min(255,int(255*col.g*k)),min(255,int(255*col.b*k))),32);
        }
        dl->AddCircleFilled({cx-5,164},3,rgb(255,255,255,175));
    }
    text(x,198,current,white,17,bold);
    slider(1,x,229,"Metallic",material.metal,0,1);slider(2,x,270,"Roughness",material.rough,.05,1);
    if(o){
        if(button(x+113,196,123,"Load texture")){
            string file=choose(false,false,true);
            if(!file.empty()){o->map(file);o->mat.color=vec3(1);notify("Texture applied");}
        }
        if(o->overrideMap&&button(x,313,236,"Clear texture override")){o->overrideMap.reset();o->texture.clear();}
    }
    float d=o&&o->overrideMap?34:0;
    section(x,317+d,"TRANSFORM");
    slider(3,x,344+d,"Rotation",o?o->yaw:scene.turn,-tau/2,tau/2);
    slider(4,x,383+d,"Tilt",o?o->tilt:scene.tilt,-tau/2,tau/2);
    slider(5,x,422+d,"Scale",o?o->scale:scene.zoom,o?.08f:.45f,o?2.f:1.12f);
    slider(9,x,461+d,"Position X",move.x,-4,4);
    slider(10,x,500+d,"Position Y",move.y,o?0.f:-1.5f,4);
    slider(11,x,539+d,"Position Z",move.z,-4,4);
    section(x,590+d,"LIGHTING");
    slider(6,x,614+d,"Key intensity",scene.strength,0,3);
    slider(7,x,653+d,"Azimuth",scene.angle,-tau/2,tau/2);
    slider(8,x,692+d,"Floor reflection",scene.reflect,0,1);
    if(H>805+d)toggle(x,738+d,"Cast shadows",scene.shadow);
    }
    box(leftBar+16,topBar+16,125,29,rgb(13,20,29,206),6);
    dl->AddCircleFilled({leftBar+31,topBar+31},3,mint);
    text(leftBar+43,topBar+21,"Perspective",white,14,bold);
    if(button(R-113,topBar+15,96,scene.animate?"Pause":"Play",scene.animate))scene.animate=!scene.animate;
    text(20,H-26,"OpenGL 3.3",mint,14,mono);
    text(150,H-26,(const char*)glGetString(GL_RENDERER),muted,13,mono);
    text(W-434,H-26,std::to_string(engine.tris)+" triangles",muted,14,mono);
    text(W-245,H-26,number(1000.f/max(ui::GetIO().Framerate,1.f),2)+" ms",white,14,mono);
    text(W-121,H-26,number(ui::GetIO().Framerate,0)+" FPS",mint,14,mono);
}
void picture(string path,int x,int y,int w,int h){
    vector<unsigned char> data(3*w*h);glPixelStorei(GL_PACK_ALIGNMENT,1);
    glReadPixels(x,y,w,h,GL_RGB,GL_UNSIGNED_BYTE,data.data());stbi_flip_vertically_on_write(1);
    if(!stbi_write_png(path.c_str(),w,h,3,data.data(),3*w))throw std::runtime_error("PNG export failed");
}
void run(GLFWwindow* window,bool check){
    engine.init();ui::CreateContext();
    auto& style=ui::GetStyle();style.WindowPadding={16,16};style.WindowRounding=9;
    style.FramePadding={8,6};style.FrameRounding=5;
    style.Colors[ImGuiCol_TitleBgActive]={.07f,.27f,.26f,1};
    style.Colors[ImGuiCol_Button]={.09f,.32f,.31f,1};
    style.Colors[ImGuiCol_FrameBg]={.08f,.1f,.14f,1};
    auto& io=ui::GetIO();io.IniFilename=nullptr;
    auto font=[&](const char* path,float size){
        if(std::ifstream(path).good())return io.Fonts->AddFontFromFileTTF(path,size);
        return io.Fonts->AddFontDefault();
    };
    regular=font("C:/Windows/Fonts/segoeui.ttf",16);
    bold=font("C:/Windows/Fonts/seguisb.ttf",18);
    mono=font("C:/Windows/Fonts/consola.ttf",15);
    ImGui_ImplGlfw_InitForOpenGL(window,true);ImGui_ImplOpenGL3_Init("#version 330 core");
    glfwSetDropCallback(window,[](GLFWwindow*,int count,const char** paths){
        if(!count||editing)return;
        try{string p=paths[0];loadScene(p,ext(p)!=".aether");}
        catch(std::exception& e){notify(e.what());}
    });
    int frame=0;
    while(!glfwWindowShouldClose(window)){
        glfwPollEvents();int w,h;glfwGetFramebufferSize(window,&w,&h);
        if(w==0||h==0){glfwWaitEventsTimeout(.2);continue;}
        W=w;H=h;ImGui_ImplOpenGL3_NewFrame();ImGui_ImplGlfw_NewFrame();ui::NewFrame();
        dl=ui::GetBackgroundDrawList();
        try{input();}catch(std::exception& e){notify(e.what());}
        int x=solo?0:leftBar,y=solo?0:bottomBar,vw=solo?w:w-leftBar-rightBar,vh=solo?h:h-topBar-bottomBar;
        engine.draw(scene,x,y,vw,vh);
        try{
            if(!solo){
                if(editing){auto prev=io.MousePos;io.MousePos={-9999,-9999};panels();io.MousePos=prev;}
                else panels();
                shaderEditor();
            }
            if(capture){
                capture=false;CreateDirectoryA("captures",nullptr);
                string name="captures/aether-"+std::to_string(GetTickCount64())+".png";
                picture(name,x,y,vw,vh);notify("Saved "+name);
            }
        }catch(std::exception& e){notify(e.what());}
        if(glfwGetTime()<until&&!check){box(x+18,H-y-59,390,36,bg,6);text(x+30,H-y-51,message,mint);}
        ui::Render();ImGui_ImplOpenGL3_RenderDrawData(ui::GetDrawData());
        if(check){
            if(frame==7){picture("build/viewport.png",x,y,vw,vh);}
            if(frame==8){picture("docs/editor.png",0,0,w,h);saveScene("build/check.aether");loadScene("assets/crystal.obj",true);}
            if(frame==10){picture("build/import.png",x,y,vw,vh);loadScene("build/check.aether",false);if(!scene.path.empty())throw std::runtime_error("Roundtrip failed");scene.wire=true;}
            if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("OpenGL error");
            if(frame==11){
                if(!scene.wire||engine.tris<10000)throw std::runtime_error("Draw test failed");
                scene.wire=false;scene.shadow=false;scene.reflect=0;scene.animate=true;
                for(auto& visible:scene.visible)visible=false;
            }
            if(frame==12){
                if(engine.tris!=0)throw std::runtime_error("Visibility failed");
                bool rejected=false;
                try{importObj("assets/missing.obj");}catch(std::exception&){rejected=true;}
                if(!rejected)throw std::runtime_error("Import validation failed");
                scene=Scene();loadScene("assets/Beacon.glb",true);duplicateObject();
                if(scene.objects.size()!=2||!selection()->chunks.at(0)->image)throw std::runtime_error("GLB image missing");
                scene.objects[0].xyz.x=-1.05f;selection()->xyz.x=1.05f;selection()->mat.color=vec3(.4f,1,.91f);
                saveScene("build/objects.aether");deleteObject();loadScene("build/objects.aether",false);
                if(scene.objects.size()!=2||scene.objects[1].xyz.x!=1.05f)throw std::runtime_error("Object restore failed");
            }
            if(frame==14){
                picture("docs/models.png",0,0,w,h);
                auto old=engine.fx.post.id;
                try{engine.fx.post.load("post","invalid syntax");}catch(std::exception&){}
                if(old!=engine.fx.post.id)throw std::runtime_error("Invalid shader replaced active program");
                engine.fx.post.load("post","vec3 shade(vec3 c,vec2 p,float t){return c.bgr;}");
                scene=Scene();appendObject(readObject("@sphere"),false);selection()->map("assets/Beacon.png");page=1;
            }
            if(frame==15){
                if(!selection()||!selection()->overrideMap)throw std::runtime_error("Texture override missing");
                saveScene("build/sphere.aether");loadScene("build/sphere.aether",false);
                if(!selection()||!selection()->overrideMap)throw std::runtime_error("Texture restore failed");
            }
            if(frame==16){
                picture("build/effects.png",0,0,w,h);scene=Scene();loadScene("assets/Beacon.gltf",true);page=0;
                if(!selection()->chunks.at(0)->image)throw std::runtime_error("glTF image missing");
                editing=true;std::snprintf(source,sizeof(source),"%s",originalShader);
            }
            if(frame==18){
                picture("build/shader.png",0,0,w,h);
                loadScene("assets/Twins.aether",false);
                if(scene.objects.size()!=2)throw std::runtime_error("Sample failed");
                break;
            }
        }
        glfwSwapBuffers(window);frame++;
        if(!check)glfwWaitEventsTimeout((scene.animate||orbit||editing||active>=0)?.009:scene.particles?.022:.075);
    }
    scene.objects.clear();
    ImGui_ImplOpenGL3_Shutdown();ImGui_ImplGlfw_Shutdown();ui::DestroyContext();engine.release();
}
int main(int argc,char** argv){
    char exe[MAX_PATH];GetModuleFileNameA(nullptr,exe,MAX_PATH);
    SetCurrentDirectoryA(string(exe).substr(0,string(exe).find_last_of("\\/")).c_str());
    bool check=argc>1&&string(argv[1])=="--check";
    SetProcessDPIAware();
    try{
        if(check){CreateDirectoryA("build",nullptr);CreateDirectoryA("docs",nullptr);}
        if(!glfwInit())throw std::runtime_error("GLFW initialization failed");
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
        glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);glfwWindowHint(GLFW_SAMPLES,4);
        glfwWindowHint(GLFW_VISIBLE,!check);
        auto win=glfwCreateWindow(1440,900,"Aether   /   Scene Studio",nullptr,nullptr);
        if(!win)throw std::runtime_error("OpenGL 3.3 context unavailable");
        glfwMakeContextCurrent(win);glfwSwapInterval(check?0:1);glfwSetWindowSizeLimits(win,1120,805,GLFW_DONT_CARE,GLFW_DONT_CARE);
        if(!gladLoadGL((GLADloadfunc)glfwGetProcAddress))throw std::runtime_error("GL initialization failed");
        run(win,check);glfwDestroyWindow(win);glfwTerminate();return 0;
    }catch(std::exception& e){
        std::ofstream("error.log")<<e.what();if(!check)MessageBoxA(nullptr,e.what(),"Aether",MB_ICONERROR);
        return 1;
    }
}


