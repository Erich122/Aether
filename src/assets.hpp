#pragma once
#include "cgltf.h"
#include "stb_image.h"
#include <memory>
#include <filesystem>
#include <cstring>
#include <cctype>
namespace fs=std::filesystem;
struct Image {
    GLuint id=0;
    ~Image(){if(id)glDeleteTextures(1,&id);}
    void load(const unsigned char* bytes,int len,const string& file=""){
        int w=0,h=0,n=0;
        auto raw=bytes?stbi_load_from_memory(bytes,len,&w,&h,&n,4):stbi_load(file.c_str(),&w,&h,&n,4);
        if(!raw)throw std::runtime_error("Cannot decode PNG or JPEG");
        glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
        glTexImage2D(GL_TEXTURE_2D,0,GL_SRGB8_ALPHA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,raw);
        stbi_image_free(raw);glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    }
};
using ImagePtr=std::shared_ptr<Image>;
struct Chunk {
    Mesh mesh; ImagePtr image;vec3 tint{1};
    ~Chunk(){mesh.clear();}
};
struct Object {
    string path,texture;
    vector<std::shared_ptr<Chunk>> chunks;
    ImagePtr overrideMap;
    vec3 xyz{0,1.88f,0};
    float yaw=0,tilt=0,scale=1;
    Material mat{{1,1,1},.08f,.43f};
    bool visible=true;
    void map(const string& filename){
        auto img=std::make_shared<Image>();img->load(nullptr,0,filename);
        overrideMap=img;texture=filename;
    }
};
string ext(const string& file){
    string e=fs::path(file).extension().string();
    for(char& c:e)c=char(std::tolower((unsigned char)c));
    return e;
}
ImagePtr gltfImage(cgltf_image* img,const string& file){
    if(!img)return {};
    auto result=std::make_shared<Image>();
    if(img->buffer_view){
        auto view=img->buffer_view;
        result->load(cgltf_buffer_view_data(view),int(view->size));
    }else if(img->uri){
        string uri=img->uri;
        if(uri.rfind("data:",0)==0){
            auto sep=uri.find(";base64,");
            if(sep==string::npos)throw std::runtime_error("Unknown image encoding");
            string code=uri.substr(sep+8);
            vector<unsigned char> decoded;unsigned bits=0;int shift=0;
            const string symbols="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
            for(char ch:code){
                if(ch=='=')break;
                auto idx=symbols.find(ch);
                if(idx==string::npos)throw std::runtime_error("Bad image encoding");
                bits=bits*64+unsigned(idx);shift+=6;
                if(shift>=8){shift-=8;decoded.push_back((bits>>shift)&255);}
            }
            if(decoded.empty())throw std::runtime_error("Empty image");
            result->load(decoded.data(),int(decoded.size()));
        }else{
            uri.resize(cgltf_decode_uri(uri.data()));
            result->load(nullptr,0,(fs::path(file).parent_path()/uri).string());
        }
    }else throw std::runtime_error("Missing glTF image");
    return result;
}
Object readObject(const string& file){
    Object obj;obj.path=file;
    if(file=="@sphere"||ext(file)==".obj"){
        auto chunk=std::make_shared<Chunk>();
        chunk->mesh.put(file=="@sphere"?surface(64,32,0):importObj(file));
        obj.chunks.push_back(chunk);return obj;
    }
    if(ext(file)!=".glb"&&ext(file)!=".gltf")throw std::runtime_error("Use OBJ, glTF or GLB");
    cgltf_options opt{};cgltf_data* data=nullptr;
    if(cgltf_parse_file(&opt,file.c_str(),&data)!=cgltf_result_success)throw std::runtime_error("Invalid glTF file");
    std::unique_ptr<cgltf_data,decltype(&cgltf_free)> owned(data,cgltf_free);
    if(cgltf_load_buffers(&opt,data,file.c_str())!=cgltf_result_success||cgltf_validate(data)!=cgltf_result_success)
        throw std::runtime_error("Invalid glTF buffers");
    std::vector<std::pair<cgltf_image*,ImagePtr>> cache;
    vector<Shape> shapes;
    vec3 low(1e30f),high(-1e30f);
    auto scene=data->scene?data->scene:(data->scenes_count?data->scenes:nullptr);
    size_t count=0;
    for(size_t ni=0;ni<data->nodes_count;ni++){
        auto node=data->nodes+ni;if(!node->mesh)continue;
        if(scene){
            auto root=node;while(root->parent)root=root->parent;
            bool found=false;for(size_t i=0;i<scene->nodes_count;i++)if(scene->nodes[i]==root)found=true;
            if(!found)continue;
        }
        mat4 matrix;cgltf_node_transform_world(node,value_ptr(matrix));
        mat3 normals=transpose(inverse(mat3(matrix)));
        for(size_t j=0;j<node->mesh->primitives_count;j++){
            auto& p=node->mesh->primitives[j];
            if(p.type!=cgltf_primitive_type_triangles)continue;
            auto at=[&](cgltf_attribute_type t){return cgltf_find_accessor(&p,t,0);};
            auto pos=at(cgltf_attribute_type_position),n=at(cgltf_attribute_type_normal),uv=at(cgltf_attribute_type_texcoord);
            if(!pos||p.has_draco_mesh_compression)throw std::runtime_error("Unsupported compressed mesh");
            size_t num=p.indices?p.indices->count:pos->count;
            count+=num;if(count>9000000)throw std::runtime_error("Model exceeds 3M triangles");
            Shape shape;
            for(size_t k=0;k+2<num;k+=3){
                Vertex tri[3]{};
                for(int m=0;m<3;m++){
                    size_t i=p.indices?cgltf_accessor_read_index(p.indices,k+m):k+m;
                    auto& v=tri[m];
                    if(i>=pos->count||!cgltf_accessor_read_float(pos,i,value_ptr(v.p),3))throw std::runtime_error("Bad position");
                    v.p=vec3(matrix*vec4(v.p,1));
                    if(n&&cgltf_accessor_read_float(n,i,value_ptr(v.n),3))v.n=normals*v.n;
                    if(uv)cgltf_accessor_read_float(uv,i,value_ptr(v.uv),2);
                    low=min(low,v.p);high=max(high,v.p);
                }
                vec3 normal=cross(tri[1].p-tri[0].p,tri[2].p-tri[0].p);
                if(!(length(normal)>1e-12f))continue;
                for(auto& v:tri){v.n=normalize(length(v.n)>1e-8f?v.n:normal);shape.push_back(v);}
            }
            if(shape.empty())continue;
            auto chunk=std::make_shared<Chunk>();
            if(p.material&&p.material->has_pbr_metallic_roughness){
                auto& pbr=p.material->pbr_metallic_roughness;
                chunk->tint=pow(make_vec3(pbr.base_color_factor),vec3(1.f/2.2f));
                if(pbr.base_color_texture.texture){
                    auto image=pbr.base_color_texture.texture->image;
                    for(auto& hit:cache)if(hit.first==image)chunk->image=hit.second;
                    if(!chunk->image){chunk->image=gltfImage(image,file);cache.emplace_back(image,chunk->image);}
                }
                if(shapes.empty()){obj.mat.metal=pbr.metallic_factor;obj.mat.rough=max(.05f,pbr.roughness_factor);}
            }
            shapes.push_back(std::move(shape));obj.chunks.push_back(chunk);
        }
    }
    float radius=0;
    for(auto& shape:shapes)for(auto& v:shape){v.p-=(low+high)*.5f;radius=max(radius,length(v.p));}
    if(!std::isfinite(radius)||radius<1e-8f)throw std::runtime_error("No usable glTF triangles");
    for(size_t i=0;i<shapes.size();i++){
        for(auto& v:shapes[i])v.p*=1.45f/radius;
        obj.chunks[i]->mesh.put(shapes[i]);
    }
    return obj;
}
