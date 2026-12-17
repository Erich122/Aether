#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "tiny_obj_loader.h"
#include <vector>
#include <string>
#include <stdexcept>
using namespace glm;
using std::vector;
using std::string;
constexpr float tau=6.283185307f;
struct Vertex {vec3 p,n;vec2 uv{0};};
using Shape=vector<Vertex>;
void quad(Shape& m,Vertex a,Vertex b,Vertex c,Vertex d){
    m.insert(m.end(),{a,b,c,a,c,d});
}
// Revolve a profile around Y. Each segment has independent normals at its ends.
Shape surface(int slices,int rows,int kind,float tube=.065f){
    Shape m;
    auto vertex=[=](int i,int j){
        float a=tau*i/slices,b=tau*j/rows;
        vec3 axis(cos(a),0,sin(a)),up(0,1,0);
        if(kind==0){
            vec3 p=axis*cos(b*.5f-tau*.25f)+up*sin(b*.5f-tau*.25f);
            return Vertex{p,p,{float(i)/slices,1.f-float(j)/rows}};
        }
        vec3 n=axis*cos(b)+up*sin(b);
        return Vertex{axis+tube*n,n};
    };
    for(int i=0;i<slices;i++)for(int j=0;j<rows;j++)
        quad(m,vertex(i,j),vertex(i,j+1),vertex(i+1,j+1),vertex(i+1,j));
    return m;
}
Shape cylinder(int slices){
    Shape m;
    for(int i=0;i<slices;i++){
        float a=tau*i/slices,b=tau*(i+1)/slices;
        vec3 p(cos(a),0,sin(a)),q(cos(b),0,sin(b)),u(0,1,0);
        quad(m,{p-u,p},{p+u,p},{q+u,q},{q-u,q});
        m.insert(m.end(),{{u,u},{q+u,u},{p+u,u},{-u,-u},{p-u,-u},{q-u,-u}});
    }
    return m;
}
Shape importObj(const string& filename){
    tinyobj::ObjReader reader; tinyobj::ObjReaderConfig cfg;
    cfg.triangulate=true;
    if(!reader.ParseFromFile(filename,cfg))throw std::runtime_error("Unable to read OBJ");
    auto& a=reader.GetAttrib();
    Shape out;
    vec3 lo(1e30f),hi(-1e30f);
    for(auto& shape:reader.GetShapes()){
        auto& idx=shape.mesh.indices;
        for(size_t i=0;i+2<idx.size();i+=3){
            Vertex t[3]{};
            for(int j=0;j<3;j++){
                auto k=idx[i+j];
                if(k.vertex_index<0||3ull*k.vertex_index+2>=a.vertices.size())
                    throw std::runtime_error("Invalid vertex index");
                t[j].p=make_vec3(&a.vertices[size_t(k.vertex_index)*3]);
                if(k.texcoord_index>=0&&2ull*k.texcoord_index+1<a.texcoords.size()){
                    t[j].uv=make_vec2(&a.texcoords[size_t(k.texcoord_index)*2]);
                    t[j].uv.y=1-t[j].uv.y;
                }
                if(k.normal_index>=0&&3ull*k.normal_index+2<a.normals.size())
                    t[j].n=make_vec3(&a.normals[size_t(k.normal_index)*3]);
            }
            vec3 n=cross(t[1].p-t[0].p,t[2].p-t[0].p);
            if(!(length(n)>1e-10f))continue;
            for(auto& v:t){
                lo=min(lo,v.p);hi=max(hi,v.p);
                if(!(length(v.n)>1e-5f))v.n=normalize(n);
                out.push_back(v);
            }
        }
    }
    if(out.empty())throw std::runtime_error("No usable faces in OBJ");
    float radius=0;
    for(auto& v:out){v.p-=(lo+hi)*.5f;radius=max(radius,length(v.p));}
    if(!std::isfinite(radius)||radius<1e-8f)throw std::runtime_error("Invalid OBJ scale");
    for(auto& v:out)v.p*=1.45f/radius;
    return out;
}
struct Mesh{
    GLuint vao=0,vbo=0; int size=0;
    void put(const Shape& vertices){
        if(!vao){glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);}
        size=int(vertices.size());
        glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,size*sizeof(Vertex),vertices.data(),GL_STATIC_DRAW);
        for(int i=0;i<2;++i){
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)(i*sizeof(vec3)));
        }
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,uv));
    }
    void draw(){glBindVertexArray(vao);glDrawArrays(GL_TRIANGLES,0,size);}
    void clear(){glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);}
};
