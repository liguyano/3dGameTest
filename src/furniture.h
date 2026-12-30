#pragma once
#include "world.h"
#include <optional>

class Furniture {
public:
    static constexpr int capacity=16, firstId=10;
    static constexpr const char* names[]={
        "BED","PLUSH","NIGHTSTAND","BAMBOO","BOOKCASE","WARDROBE","TEA TABLE","SHOE CABINET"
    };
    static bool item(int id){return id>=firstId && id<firstId+int(std::size(names));}
    struct Piece {
        int id;
        size_t collider;
        Block original;
        int turns=0;
    };
    struct Placement { Piece* piece; Block box; int turns; };

    void registerMesh(const char* file,size_t first,size_t relativeIndex,const Block& bounds);
    void bind(size_t base,size_t count);
    void pack(float* poses) const;
    Piece* target(V origin,V direction);
    bool supporting(const Piece& p,V player) const;
    std::optional<Placement> placement(int id,int turns,V origin,V direction);
    void remove(Piece& p){house[p.collider].solid=false;}
    void place(const Placement& plan){
        house[plan.piece->collider]=plan.box;
        plan.piece->turns=plan.turns;
    }
private:
    size_t houseEnd=0;
    std::vector<Piece> pieces;
};
