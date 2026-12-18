#pragma once
#include <cstdlib>
#include <vector>

namespace Sand {
// Concentric grids measured in centimetres. A midpoint on each inward edge
// eliminates T junctions: the coarse edge follows both displaced fine edges.
// The 348 m outer half extent still covers the whole bowl from the far gate.
struct SandBed {
    static constexpr int Radius=68,Levels=9,Stride=2*Radius+1;
    template<class EmitPoint,class EmitFace>
    static void mesh(EmitPoint point,EmitFace face){
        std::vector<int> grid(Stride*Stride);
        auto index=[&](int x,int y)->int&{return grid[(y+Radius)*Stride+x+Radius];};
        for(int level=0;level<Levels;++level){
            const int hole=level?Radius/2:0;
            const int size=2<<level;
            for(int y=-Radius;y<=Radius;++y)for(int x=-Radius;x<=Radius;++x){
                if(std::abs(x)<hole&&std::abs(y)<hole)continue;
                index(x,y)=point(x*size,y*size);
            }
            for(int y=-Radius;y<Radius;++y)for(int x=-Radius;x<Radius;++x){
                bool insideX=x>=-hole&&x<hole,insideY=y>=-hole&&y<hole;
                if(insideX&&insideY)continue;
                int v[]={index(x,y),index(x+1,y),index(x+1,y+1),index(x,y+1)};
                int edge=-1,mid=-1;
                if(insideX&&(y==hole||y==-hole-1)){
                    edge=y==hole?0:2;
                    mid=point(x*size+size/2,(y==hole?hole:-hole)*size);
                }else if(insideY&&(x==hole||x==-hole-1)){
                    edge=x==hole?3:1;
                    mid=point((x==hole?hole:-hole)*size,y*size+size/2);
                }
                if(edge<0){
                    face(v[0],v[1],v[2]);face(v[0],v[2],v[3]);
                }else{
                    int a=v[edge],b=v[(edge+1)%4],c=v[(edge+2)%4],d=v[(edge+3)%4];
                    face(a,mid,d);face(mid,b,c);face(mid,c,d);
                }
            }
        }
    }
};
} // namespace Sand
