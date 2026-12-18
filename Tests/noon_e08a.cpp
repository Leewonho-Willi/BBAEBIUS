#include "../Source/BBAEBIUS/StoryEpilogue.h"
#include <cassert>
#include <cstdio>
#include <cwchar>
#include <vector>
struct FVector {
    double x=0,y=0,z=0;
    FVector(double a=0,double b=0,double c=0):x(a),y(b),z(c){}
    FVector operator+(FVector v)const{return {x+v.x,y+v.y,z+v.z};}
    FVector Rotation()const{return *this;}
};
struct FVector2D{static const FVector2D ZeroVector;};
const FVector2D FVector2D::ZeroVector{};
struct FLinearColor{FLinearColor(float,float,float){}};
FVector WorldPoint(Sand::V v){return {100*v.x,100*v.y,100*v.z};}
struct USceneComponent {
    virtual ~USceneComponent()=default;
    void RegisterComponent(){}
    void SetupAttachment(USceneComponent*){}
    void SetWorldLocation(FVector v){assert(v.z< -9000);}
    void SetRelativeLocation(FVector){}
};
struct UProceduralMeshComponent:USceneComponent {int count=0;};
enum class ELightUnits{Lumens};
struct UPointLightComponent:USceneComponent {
    void SetIntensityUnits(ELightUnits){}
    void SetIntensity(float v){assert(v>0);}
    void SetAttenuationRadius(float){}
    void SetLightColor(FLinearColor){}
    void SetSourceRadius(float){}
    void SetCastShadows(bool){}
};
struct AActor {
    USceneComponent* root=nullptr;
    std::vector<USceneComponent*> owned;
    void SetRootComponent(USceneComponent* c){root=c;}
    USceneComponent* GetRootComponent(){return root;}
    void Destroy(){for(auto o:owned)delete o;owned.clear();}
} actor;
struct UWorld{template<class T>T* SpawnActor(){return &actor;}};
template<class T>T* NewObject(AActor* a){auto item=new T;a->owned.push_back(item);return item;}
UProceduralMeshComponent* ForumPiece(USceneComponent*,const Sand::Mesh& mesh){
    auto m=NewObject<UProceduralMeshComponent>(&actor);m->count=mesh.size;return m;
}
struct Runtime{
    int updates=0;
    void Upload(UProceduralMeshComponent* m,int section,const Sand::Mesh& mesh){
        assert(!section&&m->count==mesh.size&&mesh.size>0);updates++;
    }
};
struct AArenaView {
    struct {float AutoExposureBias,VignetteIntensity;} PostProcessSettings;
    FVector2D GateOffset;
    FVector eye;
    AArenaView* GetCameraComponent(){return this;}
    void SetFieldOfView(float lens){assert(lens>30&&lens<90);}
    void SetActorLocationAndRotation(FVector p,FVector){eye=p;}
};
#define TEXT(x) L##x
struct FPerformer {
    struct Rig {float Oath=0,SealHand=0,SealLift=0;} Animation;
    struct Body {
        int morphs=0;
        AActor owner;
        void SetMorphTarget(const wchar_t*,float){++morphs;}
        AActor* GetOwner(){return &owner;}
    } Model;
    struct Gear {
        bool visible=true;
        void SetVisibility(bool b,bool){visible=b;}
    } Blade,Buckler;
    Body* Skin=nullptr;
    Gear *Sword=nullptr,*Shield=nullptr;
    Rig* Pose=nullptr;
    bool Extra=false;
    void Update(UWorld*,const Sand::Fighter& p,int style,float,float,bool,int gear){
        assert(p.hp>0&&p.p.z< -140&&style==-1&&gear==0);
        Skin=&Model;Pose=&Animation;Sword=&Blade;Shield=&Buckler;
    }
};
#include "../Source/BBAEBIUS/StoryEpilogueScene.inl"
int main(){
    FStoryEpilogueScene scene;UWorld world;AArenaView view;Runtime host;
    for(bool won:{true,false}){
        Sand::Game g;g.selectSeries(Sand::Series::Story);
        g.phase=won?Sand::Champion:Sand::Defeat;g.level=18;g.wait=1;
        Sand::StoryEpilogue film;assert(film.begin(g,false));
        int captions=0,frames=0;
        while(film.active()){
            assert(scene.Frame(&world,&view,host,g,film));
            assert((view.eye.z< -9000)==won);
            if(won)assert(actor.owned.size()==6);else assert(actor.owned.empty());
            scene.Caption(film,[&](float a){assert(a>=0&&a<=1);},
                [&](const wchar_t* s){assert(s&&std::wcslen(s)>10);++captions;});
            ++frames;film.advance(g,1.f/30,false,false);
        }
        assert(captions>80&&captions<frames);
        assert(!scene.Frame(&world,&view,host,g,film));
        scene.Close();assert(actor.owned.empty());
    }
    assert(host.updates>600);
    Sand::Game g;g.selectSeries(Sand::Series::Story);g.level=18;g.wait=1;g.phase=Sand::Champion;
    Sand::StoryEpilogue film;assert(film.begin(g,false));
    FPerformer actorCopy;
    for(int i=0;i<105;i++){
        assert(scene.Frame(&world,&view,host,g,film,16.f/9,&actorCopy));
        assert(actorCopy.Skin&&actorCopy.Model.morphs>0&&!actorCopy.Blade.visible&&!actorCopy.Buckler.visible);
        assert(scene.Moving.size<28836&&scene.Moving.size>6000);
        film.advance(g,1.f/30,false,false);
    }
    assert(actorCopy.Pose->SealHand>0&&actorCopy.Pose->SealLift>25);
    film.advance(g,.01f,true,false);
    assert(!scene.Frame(&world,&view,host,g,film,16.f/9,&actorCopy));
    assert(!actorCopy.Skin&&actor.owned.empty());
    printf("Scene updates %d, two cameras, both subtitles, stable objects and teardown OK\n",host.updates);
}
