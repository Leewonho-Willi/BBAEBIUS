#include "../Source/BBAEBIUS/CameraTuning.h"
#include <cassert>
#include <climits>
#include <cstring>
#include <cstdio>
using T=Sand::CameraTuning;
using K=T::Value;
static bool near(float a,float b){return std::fabs(a-b)<.000002f;}
int main(){
    T t;
    T::Editor edit;
    auto type=[&](K key,const char* word){
        edit.begin(key,t);
        edit.erase();
        while(*word)assert(edit.append(*word++));
        return edit.commit(t);
    };
    for(int n=-3;n<10;++n)assert(T::legacy(n)==(n>=1&&n<=6?n*100:300));
    assert(T::fromDisk(K::Y,INT_MAX,237)==237);
    assert(T::fromDisk(K::X,INT_MIN,300)==300);
    assert(T::fromDisk(K::Tracking,-1,100)==100);
    assert(near(t.look(2.f,3.f,false).yaw,.006f));
    assert(near(t.look(2.f,3.f,false).pitch,-.009f));
    assert(type(K::X,"2.37")&&t.x==237&&t.y==237);
    t.link(false);
    assert(type(K::Y,"1,8")&&t.x==237&&t.y==180);
    assert(type(K::Tracking,"65"));
    t.flipX=t.flipY=true;
    const auto a=t.look(240.f,120.f,true);
    assert(near(a.yaw,-.36972f)&&near(a.pitch,.1404f));
    for(int hz=30;hz<=240;hz*=2){
        const auto b=t.look(240.f/hz,120.f/hz,true);
        assert(near(a.yaw,b.yaw*hz)&&near(a.pitch,b.pitch*hz));
    }
    assert(t.look(NAN,INFINITY,false).yaw==0&&t.look(NAN,INFINITY,false).pitch==0);
    assert(!type(K::X,"0")&&!type(K::X,"")&&!type(K::X,".")&&!type(K::X,"10.01"));
    assert(t.x==237&&t.y==180&&edit.invalid);
    assert(type(K::X,".01")&&t.x==1&&type(K::Y,"10.")&&t.y==1000);
    edit.begin(K::Y,t);
    assert(!std::strcmp(edit.text,"10.00")&&edit.selected);
    assert(!edit.append('z')&&edit.selected);
    assert(edit.append('5')&&edit.append('.')&&!edit.append('.')&&edit.append('2')&&edit.append('1'));
    assert(!edit.append('2')&&!std::strcmp(edit.text,"5.21"));
    edit.erase();
    assert(edit.commit(t)&&t.y==520&&!edit.commit(t));
    t.link(true);assert(t.y==t.x);
    assert(!type(K::Master,"101")&&type(K::Master,"0")&&t.master==0);
    t.resetMouse();assert(t.master==0&&t.x==300&&t.y==300&&!t.flipX&&!t.flipY&&t.linked&&t.tracking==100);
    const K fields[]={K::X,K::Y,K::Tracking,K::Master,K::Score,K::Foley,K::Dialogue};
    for(K k:fields){
        for(int i=T::low(k);i<=T::high(k);++i){
            t.set(k,i);
            assert(T::position(k,t.fraction(k))==i);
            edit.begin(k,t);
            assert(edit.commit(t)&&t.read(k)==i);
        }
        assert(T::position(k,-4)==T::low(k)&&T::position(k,4)==T::high(k));
        t.set(k,-999);assert(t.read(k)==T::low(k));
    }
    t.resetSound();
    assert(t.master==100&&t.score==100&&t.foley==100&&t.dialogue==100);
    std::puts("A03 PASS: all slider positions, edit, migration, 30/60/120/240 Hz input");
}
