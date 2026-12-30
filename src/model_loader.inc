// Static glTF/GLB triangle mesh import. Included after Vertex and mesh helpers.
#define CGLTF_IMPLEMENTATION
#include <cgltf.h>
#include <string>
#include <limits>

bool loadGLB(const char* path,float x,float y,float z,float scale,bool collision,bool monsterParts,bool separateMagazine){
    cgltf_options opt{};cgltf_data* data=nullptr;
    const unsigned char* packedBytes=nullptr;
    size_t packedSize=0;
    if(gameResources.get(path,packedBytes,packedSize)){
        const cgltf_result parsed=cgltf_parse(&opt,packedBytes,static_cast<cgltf_size>(packedSize),&data);
        if(parsed==cgltf_result_success){
            // GLB binary chunks are embedded in the archive entry. External .bin
            // sidecars are not needed by the project's current self-contained GLB assets.
            if(cgltf_load_buffers(&opt,data,nullptr)!=cgltf_result_success){
                SDL_Log("Packed model has an external/unavailable buffer: %s",path);
                cgltf_free(data);data=nullptr;
            }
        }else{
            SDL_Log("Cannot parse packed model %s (cgltf error %d); trying loose file.",path,int(parsed));
        }
    }
    if(!data){
        if(cgltf_parse_file(&opt,path,&data)!=cgltf_result_success){
            SDL_Log("Cannot open model in game.pak or as loose file: %s",path);return false;
        }
        if(cgltf_load_buffers(&opt,data,path)!=cgltf_result_success){
            SDL_Log("Invalid model buffers: %s",path);cgltf_free(data);return false;
        }
    }
    if(cgltf_validate(data)!=cgltf_result_success){
        SDL_Log("Invalid model: %s",path);cgltf_free(data);return false;
    }
    size_t start=sceneVertices.size();
    auto visit=[&](auto&& self,const cgltf_node* node)->void{
        bool skip=separateMagazine && node->name && std::strncmp(node->name,"magazine",8)==0;
        if(node->mesh && !skip){
            float part=0;
            if(monsterParts){
                std::string n=node->name?node->name:"";
                part=10;
                if(n=="left_thigh"||n=="left_shin"||n=="left_boot"||n=="knee_patch")part=11;
                if(n=="right_thigh"||n=="right_shin"||n=="right_boot")part=12;
                if(n=="left_upper_arm"||n=="left_forearm"||n=="left_hand"||n=="left_wing")part=13;
                if(n=="right_upper_arm"||n=="right_forearm"||n=="right_hand"||n=="right_wing")part=14;
            }
            float m[16];cgltf_node_transform_world(node,m);
            for(size_t k=0;k<node->mesh->primitives_count;++k){
                const auto& p=node->mesh->primitives[k];
                if(p.type!=cgltf_primitive_type_triangles)continue;
                const cgltf_accessor *positions=nullptr,*colors=nullptr;
                for(size_t a=0;a<p.attributes_count;++a){
                    const auto& attr=p.attributes[a];
                    if(attr.type==cgltf_attribute_type_position)positions=attr.data;
                    if(attr.type==cgltf_attribute_type_color && attr.index==0)colors=attr.data;
                }
                if(!positions || positions->is_sparse || (colors&&colors->is_sparse))continue;
                V base{1,1,1};
                if(p.material&&p.material->has_pbr_metallic_roughness){
                    const float* c=p.material->pbr_metallic_roughness.base_color_factor;
                    base={c[0],c[1],c[2]};
                }
                size_t count=p.indices?p.indices->count:positions->count;
                if(p.indices&&p.indices->is_sparse)continue;
                for(size_t i=0;i+2<count;i+=3){
                    V pts[3],rgb[3];bool valid=true;
                    for(size_t j=0;j<3;++j){
                        size_t idx=p.indices?cgltf_accessor_read_index(p.indices,i+j):i+j;
                        float v[3]{},c[4]{1,1,1,1};
                        if(idx>=positions->count||!cgltf_accessor_read_float(positions,idx,v,3)){valid=false;break;}
                        if(colors&&(idx>=colors->count||!cgltf_accessor_read_float(colors,idx,c,4))){valid=false;break;}
                        pts[j]={x+scale*(m[0]*v[0]+m[4]*v[1]+m[8]*v[2]+m[12]),
                                y+scale*(m[1]*v[0]+m[5]*v[1]+m[9]*v[2]+m[13]),
                                z+scale*(m[2]*v[0]+m[6]*v[1]+m[10]*v[2]+m[14])};
                        rgb[j]={base.x*c[0],base.y*c[1],base.z*c[2]};
                    }
                    if(!valid)continue;
                    V n=cross(sub(pts[1],pts[0]),sub(pts[2],pts[0]));
                    float len=std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z);
                    if(!(len>1e-7f))continue;
                    n={n.x/len,n.y/len,n.z/len};
                    for(int j=0;j<3;++j)sceneVertices.push_back({pts[j],n,rgb[j],part});
                }
            }
        }
        for(size_t i=0;i<node->children_count;++i)self(self,node->children[i]);
    };
    const cgltf_scene* s=data->scene?data->scene:(data->scenes_count?&data->scenes[0]:nullptr);
    if(s)for(size_t i=0;i<s->nodes_count;++i)visit(visit,s->nodes[i]);
    else for(size_t i=0;i<data->nodes_count;++i)if(!data->nodes[i].parent)visit(visit,&data->nodes[i]);
    cgltf_free(data);
    size_t added=sceneVertices.size()-start;
    if(!added){SDL_Log("No supported triangles in %s",path);return false;}
    SDL_Log("Loaded GLB: %s (%zu triangles)",path,added/3);
    // A simple bounding box, matching imported geometry in world coordinates.
    V lo=sceneVertices[start].pos,hi=lo;
    for(size_t i=start;i<sceneVertices.size();++i){
        V p=sceneVertices[i].pos;
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
    if(collision)house.push_back({lo.x,lo.y,lo.z,hi.x-lo.x,hi.y-lo.y,hi.z-lo.z,0,0,0,true});
    return true;
}
