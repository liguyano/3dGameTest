#pragma once
// Eastern valley. Edges coincide with the one-metre terrain grid, so the
// walking surface, projectile tests and visible embankments share heights.
namespace Farm {
constexpr int rows[]={-41,-29,-12,1,6,17,32,42};
constexpr int columns=5,west=19,east=91,north=rows[0],south=rows[7];
constexpr int ditch=2,road=4;
constexpr float slopeWidth=2.f;
// Jitter each interior boundary independently, keeping plots at least 8 m wide.
struct Layout {
    int edges[6][columns+1]{};
    constexpr Layout(){
        unsigned seed=72617;
        for(auto& line:edges){
            line[0]=west;line[columns]=east;
            for(int i=1;i<columns;++i){
                seed=1664525u*seed+1013904223u;
                line[i]=west+(east-west)*i/columns+int((seed>>16)%7)-3;
            }
        }
    }
};
constexpr Layout layout{};
int rowAt(float z){
    if(z<road)return z<rows[1]?0:z<rows[2]?1:2;
    return z<rows[5]?3:z<rows[6]?4:5;
}
float uphill(float z,int row){
    return row<3?rows[row+1]-z:z-rows[row+1];
}
float level(float z){
    constexpr float levels[]={5.1f,2.55f,.32f,.24f,2.35f,4.8f};
    int row=rowAt(z);
    float lower=row==2||row==3?0.f:levels[row<3?row+1:row-1];
    return lower+(levels[row]-lower)*std::clamp(uphill(z,row)/slopeWidth,0.f,1.f);
}
float apron(float x,float z){
    float dx=std::max({west-x,x-east,0.f}),dz=std::max({north-z,z-south,0.f});
    return std::max(0.f,level(z)-.8f*std::sqrt(dx*dx+dz*dz));
}
bool contains(float x,float z){
    return x>=west && x<=east && z>=north && z<=south;
}
bool crossing(float x){
    for(int i=1;i<columns;++i)if(std::abs(x-layout.edges[2][i])<=1)return true;
    return false;
}
float bankDistance(float x,float z){
    int row=rowAt(z);
    float d=std::max(0.f,uphill(z,row)-slopeWidth);
    d=std::min(d,std::abs(z-rows[row<3?row:row+2]));
    for(int e:layout.edges[row])d=std::min(d,std::abs(x-e));
    return d;
}
float height(float x,float z){
    if(z==ditch)return crossing(x)||x==west||x==east?.045f:-.20f;
    if(z>=3 && z<=5)return .035f;
    return level(z)+(bankDistance(x,z)==0?.15f:-.035f);
}
struct Plot {V soil;float growth;};
constexpr Plot plots[]={
    {{.43f,.32f,.215f},.63f},{{.35f,.245f,.165f},0},{{.44f,.36f,.21f},.96f},
    {{.37f,.27f,.19f},.27f},{{.41f,.32f,.22f},.78f},{{.47f,.355f,.235f},.42f}
};
constexpr int varieties[][columns]={
    {1,3,2,0,4},{4,0,5,1,2},{0,1,2,4,3},
    {3,4,5,0,1},{2,5,1,4,0},{0,1,4,3,2}
};
const Plot& plot(int col,int row){return plots[varieties[row][col]];}
const Plot& plotAt(float x,float z){
    int col=0,row=rowAt(z);
    while(col<columns-1&&x>=layout.edges[row][col+1])++col;
    return plot(col,row);
}
bool path(float x,float z){return x>=16 && x<east && z>=3 && z<5;}
}
