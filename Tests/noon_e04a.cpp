#include "../Source/BBAEBIUS/ArmorerRoom.h"
#include "../Source/BBAEBIUS/ArmoryVisit.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
int main(){
    Mesh m; Shop::buildRoom(m);
    int cover=0,pillow=0;
    for(int i=0;i<m.size;++i){
        V p=m.data[i].p;
        if(p.x< -4.24f||p.x> -3.43f||p.y<.40f||p.y>2.36f)continue;
        if(p.z>.485f&&p.z<.56f&&p.y<1.8f)++cover;
        if(p.z>.56f&&p.z<.66f&&p.y>1.8f)++pillow;
    }
    assert(cover>300&&pillow>50);
    Shop::Visit v;
    auto clear=[&](){
        assert(v.position.x>=-3.16f||v.position.y<=.12f);
        assert(v.eye().z>1.5f);
    };
    clear();
    for(int i=0;i<30;i++){v.walk(1.f/60,Forward,0,0);clear();}
    for(int i=0;i<60;i++){v.walk(1.f/60,Right,0,0);clear();}
    assert(v.atDoor());
    printf("Cot %d cover and %d pillow vertices, door path clear, %d room triangles\n",cover,pillow,m.size/3);
}
