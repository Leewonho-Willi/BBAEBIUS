#pragma once
#include "Scene.h"
#include <vector>

namespace Sand {
// Sample the support function of the actual equipped mesh in object space.
// Keep both faces, the handle, rim, and boss. The visual mesh has thousands
// of duplicate triangle corners, but Chaos needs only the outer support points.
struct ShieldHull {
    std::vector<V> points;
    static constexpr int Sectors=64;
    void addExtreme(const Mesh& mesh,V dir){
        if(!mesh.size)return;
        V best=mesh.data[0].p;
        float d=dot(best,dir);
        for(int i=1;i<mesh.size;++i){
            const auto p=mesh.data[i].p;
            float k=dot(p,dir);
            if(k>d){d=k;best=p;}
        }
        for(auto p:points)if(dot(p-best,p-best)<1.e-8f)return;
        points.push_back(best);
    }
    void fit(const Mesh& mesh){
        points.clear();
        addExtreme(mesh,Up);addExtreme(mesh,Up*(-1));
        for(int i=0;i<Sectors;++i){
            V aim=dir(Tau*i/Sectors);
            for(float z:{-24.f,-6.f,-3.f,-1.75f,-1.f,-.54f,-.22f,0.f,.22f,.54f,1.f,1.75f,3.f,6.f,24.f})
                addExtreme(mesh,aim+Up*z);
        }
    }
    float minHeight(V vertical)const{
        float low=1.e6f;
        for(auto p:points)low=fminf(low,dot(p,vertical));
        return low;
    }
};
} // namespace Sand
