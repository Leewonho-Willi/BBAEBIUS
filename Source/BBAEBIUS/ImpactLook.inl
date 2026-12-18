// Visual weights only. Scale and scatter do not feed hit rules, HP or AI.
struct ImpactLook {
    int zone=Chest,drops=0;
    float depth=0,scale=0,scatter=0;
    bool separated=false;
};
inline ImpactLook impactLook(int move,int zone,float depth,bool separated,float accumulated){
    ImpactLook look;
    look.depth=cap(depth);
    look.zone=zone;
    look.separated=separated;
    if(depth<=0||(move!=Slash&&move!=Thrust))return look;
    constexpr float weight[]={.86f,.71f,.78f,1.f};
    const float prior=cap(accumulated-depth);
    const float visible=cap(weight[zone]*look.depth*(move==Slash?1.f:.53f)+.12f*prior);
    look.drops=separated?27:1+int(visible*21+.5f);
    look.scale=separated?.88f:.28f+.43f*visible;
    look.scatter=separated?.99f:.29f+.49f*visible;
    return look;
}
