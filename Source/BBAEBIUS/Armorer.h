#pragma once
namespace Sand {
// One purse per run, denominated in whole denarii. Settlement is issued on
// the Fight -> win edge, never by drawing the shop or entering endless play.
struct Armorer {
    int gold=0,earned=0,selected=3;
    bool mace=false;
    float denied=0;
    unsigned paidBout=0,boughtBout=0;
    int price(int item)const{
        return item==0?85:item==1?145:item==2?75:item==3?0:-1;
    }
    bool afford(int item)const{return price(item)>=0&&gold>=price(item);}
    void settle(unsigned bout,int level,bool team){
        if(!bout||paidBout==bout)return;
        paidBout=bout;
        const int progress=level>11?10:level>1?level-1:0;
        earned=100+progress*8+(team?40:0);
        gold=gold>9999999-earned?9999999:gold+earned;
        selected=3;denied=0;
    }
    bool buy(unsigned bout,int (&upgrades)[3]){
        if(!bout||paidBout!=bout||boughtBout==bout||!afford(selected)){
            denied=1.35f;return false;
        }
        boughtBout=bout;
        gold-=price(selected);
        if(selected<=1){
            mace=selected==1;
            ++upgrades[0];
        }else if(selected==2)++upgrades[1];
        denied=0;
        return true;
    }
};
} // namespace Sand
