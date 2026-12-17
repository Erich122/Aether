#pragma once
bool editing=false;
int page=0;
char source[8192]={};
string report,applied=originalShader;
Object* selection(){
    return scene.selected<0?nullptr:&scene.objects.at(scene.selected);
}
void appendObject(Object obj,bool replaceDemo){
    if(scene.objects.size()>=6)throw std::runtime_error("Six models per scene");
    if(scene.objects.empty()&&replaceDemo){
        scene.visible[0]=scene.visible[1]=false;
    }else{
        obj.scale=.47f;
        obj.xyz=vec3(scene.objects.size()%2?-1.85f:1.85f,1.35f,.48f);
    }
    scene.objects.push_back(std::move(obj));scene.selected=int(scene.objects.size())-1;page=0;
}
void duplicateObject(){
    if(!selection()||scene.objects.size()>=6)return;
    Object dup=*selection();dup.xyz.x=dup.xyz.x<2?dup.xyz.x+.88f:dup.xyz.x-.88f;
    scene.objects.push_back(dup);scene.selected=int(scene.objects.size())-1;
}
void deleteObject(){
    if(!selection())return;
    scene.objects.erase(scene.objects.begin()+scene.selected);
    scene.selected=int(scene.objects.size())-1;
}
void persistObjects(std::ostream& out,const Scene& a){
    out<<' '<<a.bloom<<' '<<a.exposure<<' '<<a.vignette<<' '<<a.density<<' '<<a.particles
       <<' '<<a.offset.x<<' '<<a.offset.y<<' '<<a.offset.z<<' '<<a.selected<<' '<<a.objects.size();
    for(auto& o:a.objects){
        out<<'\n'<<std::quoted(o.path)<<' '<<std::quoted(o.texture)<<' '<<o.visible<<' '
           <<o.xyz.x<<' '<<o.xyz.y<<' '<<o.xyz.z<<' '<<o.yaw<<' '<<o.tilt<<' '<<o.scale<<' '
           <<o.mat.color.r<<' '<<o.mat.color.g<<' '<<o.mat.color.b<<' '<<o.mat.metal<<' '<<o.mat.rough;
    }
}
void parseObjects(std::istream& in,Scene& a){
    int n=0;
    in>>a.bloom>>a.exposure>>a.vignette>>a.density>>a.particles
      >>a.offset.x>>a.offset.y>>a.offset.z>>a.selected>>n;
    if(!in||n<0||n>6||a.selected< -1||a.selected>=n||a.density<0||a.density>2000)
        throw std::runtime_error("Invalid object list");
    for(int i=0;i<n;i++){
        string path,texture;in>>std::quoted(path)>>std::quoted(texture);
        Object o=readObject(path);
        if(!texture.empty())o.map(texture);
        in>>o.visible>>o.xyz.x>>o.xyz.y>>o.xyz.z>>o.yaw>>o.tilt>>o.scale
          >>o.mat.color.r>>o.mat.color.g>>o.mat.color.b>>o.mat.metal>>o.mat.rough;
        if(!in||o.scale<.02f||o.scale>4||o.mat.rough<.01f)throw std::runtime_error("Invalid transform");
        a.objects.push_back(std::move(o));
    }
}
void shaderEditor(){
    if(!editing)return;
    ui::SetNextWindowPos({W*.5f,H*.5f},ImGuiCond_Appearing,{.5f,.5f});
    ui::SetNextWindowSize({620,400},ImGuiCond_Appearing);
    ui::SetNextWindowSizeConstraints({490,300},{W,H});
    ui::Begin("GLSL  /  Post-processing",&editing,ImGuiWindowFlags_NoCollapse);
    ui::TextUnformatted("Edit the final color.  c = RGB     p = UV     t = elapsed seconds");
    ui::PushFont(mono);
    ui::InputTextMultiline("##code",source,sizeof(source),{-1,-126},ImGuiInputTextFlags_AllowTabInput);
    ui::PopFont();
    if(ui::Button("Compile & apply")){
        try{engine.fx.post.load("post",source);applied=source;report="Compiled. Running on the GPU.";}
        catch(std::exception& e){report=e.what();}
    }
    ui::SameLine();
    if(ui::Button("Default"))std::snprintf(source,sizeof(source),"%s",originalShader);
    ui::SameLine();
    if(ui::Button("Duotone"))std::snprintf(source,sizeof(source),"%s",R"(vec3 shade(vec3 c, vec2 p, float t) {
    float luma = dot(c, vec3(0.21, 0.72, 0.07));
    return mix(vec3(0.025,0.04,0.14), vec3(1.,0.62,0.28), luma);
})");
    ui::SameLine();
    if(ui::Button("Save GLSL")){
        std::ofstream out("studio.glsl");out<<source;out.flush();
        report=out?"Saved studio.glsl in Aether folder":"Cannot save file";
    }
    ui::SameLine();
    if(ui::Button("Load GLSL")){
        std::ifstream in("studio.glsl");std::stringstream data;data<<in.rdbuf();
        if(!in||data.str().size()>=sizeof(source))report="Check studio.glsl (max 8191 bytes)";
        else {std::snprintf(source,sizeof(source),"%s",data.str().c_str());report="Loaded. Review before compiling.";}
    }
    ui::BeginChild("Compiler",ImVec2(0,0));ui::TextWrapped("%s",report.c_str());ui::EndChild();
    ui::End();
}
void loadScene(const string&,bool);
void sceneList(){
    section(19,85,"SCENE");text(175,85,std::to_string(scene.objects.size())+"/6",mint,13,mono);
    for(int i=-1;i<int(scene.objects.size());i++){
        float y=111+(i+1)*34;
        bool sel=scene.selected==i;
        auto& visible=i<0?scene.visible[0]:scene.objects[i].visible;
        string label=i<0?"Orbital rig":fs::path(scene.objects[i].path).filename().string();
        if(i<0&&!scene.path.empty())label="Legacy OBJ";
        if(label=="@sphere")label="Sphere";
        if(label.size()>16)label=label.substr(0,13)+"...";
        if(sel||hover(12,y,198,31))box(12,y,198,31,sel?rgb(30,57,58):raised,5);
        C col=sel?mint:white;
        dl->AddNgon({30,y+15},7,col,6,1.5f);
        text(46,y+6,label,visible?col:muted,15,bold);
        dl->AddCircle({190,y+15},6,muted);
        if(visible)dl->AddCircleFilled({190,y+15},3,mint);
        if(click(12,y,160,31))scene.selected=i;
        if(click(173,y,36,31)){
            visible=!visible;if(i<0)scene.visible[1]=visible;
        }
    }
    float row=120+34*(1+scene.objects.size());
    if(button(19,row,184,"+   Add sphere"))appendObject(readObject("@sphere"),false);
    if(selection()){
        if(button(19,row+39,90,"Duplicate"))duplicateObject();
        if(button(115,row+39,88,"Remove"))deleteObject();
    }
    section(19,452,"VIEWPORT");
    if(button(19,477,88,"Shaded",!scene.wire))scene.wire=false;
    if(button(114,477,89,"Wire",scene.wire))scene.wire=true;
    if(button(19,518,184,"Reset camera   F"))resetCamera();
    if(button(19,559,184,"Reset demo")){scene=Scene();page=0;notify("Demo restored");}
    if(button(19,611,184,"</>   Shader editor")){
        editing=true;report="Apply recompiles only the post pass.";
        std::snprintf(source,sizeof(source),"%s",applied.c_str());
    }
    if(button(19,652,184,"Open Twins demo"))loadScene("assets/Twins.aether",false);
    if(H>=873){
        section(19,H-169,"CONTROLS");
        text(19,H-141,"Drag to orbit   /   Scroll to zoom",muted,13);
        text(19,H-117,"Space     Play or pause",muted,14);
        text(19,H-93,"Tab         Focus view",muted,14);
        text(19,H-69,"F12         Export frame",muted,14);
    }
}
void effectsPanel(float x){
    section(x,144,"POST-PROCESSING");
    slider(31,x,179,"Bloom",scene.bloom,0,2);
    slider(32,x,231,"Exposure",scene.exposure,.4f,1.8f);
    slider(33,x,283,"Vignette",scene.vignette,0,1);
    section(x,354,"PARTICLE FIELD");
    toggle(x,383,"Orbiting particles",scene.particles);
    slider(34,x,432,"Count",scene.density,0,2000);
    section(x,502,"STAGE");
    toggle(x,539,"Reactor",scene.visible[1]);
    toggle(x,579,"Pedestal",scene.visible[2]);
    toggle(x,619,"Floor",scene.visible[3]);
    toggle(x,654,"Cast shadows",scene.shadow);
    if(button(x,708,236,"Reset effects")){
        scene.bloom=.88f;scene.exposure=1.07f;scene.vignette=.33f;scene.particles=true;scene.density=520;
    }
}
