#include "furniture.h"
#include "ballistics.h"
#include <cstring>

void Furniture::registerMesh(const char* file,size_t first,size_t relativeIndex,const Block& bounds){
    static constexpr const char* models[]={
        "medieval_bed.glb","doraemon_doll.glb","medieval_nightstand.glb","potted_bamboo.glb",
        "bookcase.glb","wardrobe.glb","tea_table.glb","shoe_cabinet.glb"
    };
    static_assert(std::size(models)==std::size(names));
    for(size_t i=0;i<std::size(models);++i){
        if(std::strcmp(file,models[i])!=0 || pieces.size()>=capacity)continue;
        const V base{bounds.x+bounds.w*.5f,bounds.y,bounds.z+bounds.d*.5f};
        for(size_t j=first;j<sceneVertices.size();++j){
            auto& v=sceneVertices[j];
            v.pos=sub(v.pos,base);
            v.part=float(200+pieces.size());
        }
        pieces.push_back({firstId+int(i),relativeIndex,bounds});
        return;
    }
}

// Furniture is appended after removing the fallback meshes. Keep these slots
// even while stored, so terrain streaming and creature indices never shift.
void Furniture::bind(size_t base,size_t count){
    houseEnd=base+count;
    for(auto& p:pieces)p.collider+=base;
}

void Furniture::pack(float* poses) const {
    for(const auto& p:pieces){
        const Block& b=house[p.collider];
        *poses++=b.x+b.w*.5f;
        *poses++=b.y;
        *poses++=b.z+b.d*.5f;
        *poses++=b.solid?float(p.turns):-1.f;
    }
}

namespace {
bool overlaps(const Block& a,const Block& b){
    return a.x<b.x+b.w && a.x+a.w>b.x && a.z<b.z+b.d && a.z+a.d>b.z;
}
Block playerBox(V p){
    return {p.x-radius,p.y-eye,p.z-radius,2*radius,body,2*radius,0,0,0,true};
}
bool obstructs(const Block& a,const Block& b){
    return overlaps(a,b) && a.y<b.y+b.h-.004f && a.y+a.h>b.y+.004f;
}
}

Furniture::Piece* Furniture::target(V origin,V direction){
    V hit,normal;
    size_t index;
    if(!raycastWorld(origin,direction,house,SIZE_MAX,SIZE_MAX,3.6f,hit,normal,&index))return nullptr;
    for(auto& piece:pieces)if(index==piece.collider)return &piece;
    return nullptr;
}

bool Furniture::supporting(const Piece& piece,V player) const {
    const auto& base=house[piece.collider];
    auto onTop=[&](const Block& b){
        return overlaps(base,b)&&std::abs(b.y-base.y-base.h)<.035f;
    };
    if(onTop(playerBox(player)))return true;
    for(const auto& other:pieces){
        const auto& b=house[other.collider];
        if(other.collider!=piece.collider && b.solid && onTop(b))return true;
    }
    return false;
}

std::optional<Furniture::Placement> Furniture::placement(int id,int turns,V origin,V direction){
    auto match=std::find_if(pieces.begin(),pieces.end(),[&](const Piece& p){
        return p.id==id && !house[p.collider].solid;
    });
    if(match==pieces.end())return {};
    V hit,n;
    size_t supportIndex;
    if(!raycastWorld(origin,direction,house,SIZE_MAX,SIZE_MAX,4.8f,hit,n,&supportIndex)
       || n.y<.94f)return {};
    Block box=match->original;
    if(turns%2)std::swap(box.w,box.d);
    box.x=hit.x-box.w*.5f;
    box.z=hit.z-box.d*.5f;
    box.y=hit.y;
    if(obstructs(box,playerBox(origin)) || obstructs(box,doorBlock()))return {};
    // Keep the entire footprint on level ground or a single solid surface.
    if(supportIndex!=SIZE_MAX){
        if(supportIndex>=houseEnd)return {};
        const auto& b=house[supportIndex];
        if(box.x<b.x-.005f || box.z<b.z-.005f ||
           box.x+box.w>b.x+b.w+.005f || box.z+box.d>b.z+b.d+.005f)return {};
        box.y=b.y+b.h;
    }else{
        for(float u:{0.f,.5f,1.f})for(float v:{0.f,.5f,1.f})
            if(std::abs(terrainHeight(box.x+u*box.w,box.z+v*box.d)-box.y)>.045f)return {};
    }
    for(const auto& b:house)if(b.solid && obstructs(box,b))return {};
    return Placement{&*match,box,turns};
}
