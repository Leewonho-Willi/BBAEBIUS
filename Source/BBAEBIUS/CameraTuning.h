#pragma once
#include <cmath>

// Hundredths are the saved representation and the unit for keyboard nudges.
// Mouse motion is an accumulated delta from the viewport, never a rate.
namespace Sand {
struct CameraTuning {
    enum class Value { X, Y, Tracking, Master, Score, Foley, Dialogue };
    static constexpr int Default = 300;
    int x=Default,y=Default,tracking=100;
    bool linked=true,flipX=false,flipY=false;
    int master=100,score=100,foley=100,dialogue=100;
    static constexpr bool decimal(Value k){return k==Value::X || k==Value::Y;}
    static constexpr int low(Value k){return decimal(k)||k==Value::Tracking?1:0;}
    static constexpr int high(Value k){return decimal(k)?1000:100;}
    static constexpr int clamp(Value k,int n){return n<low(k)?low(k):n>high(k)?high(k):n;}
    static constexpr int legacy(int n){return n>=1&&n<=6?n*100:Default;}
    static constexpr int fromDisk(Value k,int n,int fallback){
        return n>=low(k)&&n<=high(k)?n:clamp(k,fallback);
    }
    int read(Value k)const{
        switch(k){
        case Value::X:return x;
        case Value::Y:return y;
        case Value::Tracking:return tracking;
        case Value::Master:return master;
        case Value::Score:return score;
        case Value::Foley:return foley;
        case Value::Dialogue:return dialogue;
        }
        return 0;
    }
    void set(Value k,int n){
        n=clamp(k,n);
        switch(k){
        case Value::X:x=n;if(linked)y=x;break;
        case Value::Y:y=n;if(linked)x=y;break;
        case Value::Tracking:tracking=n;break;
        case Value::Master:master=n;break;
        case Value::Score:score=n;break;
        case Value::Foley:foley=n;break;
        case Value::Dialogue:dialogue=n;break;
        }
    }
    void link(bool together){linked=together;if(linked)y=x;}
    void resetMouse(){x=y=Default;tracking=100;linked=true;flipX=flipY=false;}
    void resetSound(){master=score=foley=dialogue=100;}
    static int position(Value k,float t){
        if(!std::isfinite(t)||t<=0)return low(k);
        if(t>=1)return high(k);
        return low(k)+int(.5f+t*float(high(k)-low(k)));
    }
    float fraction(Value k)const{return float(read(k)-low(k))/float(high(k)-low(k));}
    struct Delta {float yaw,pitch;};
    Delta look(float dx,float dy,bool holdingFocus)const{
        const float scale=(holdingFocus?tracking*.01f:1.f)*.00001f;
        return {std::isfinite(dx)?dx*x*scale*(flipX?-1.f:1.f):0.f,
                std::isfinite(dy)?dy*y*scale*(flipY?1.f:-1.f):0.f};
    }

    // A small numeric editor handles both decimal sensitivities and percentages.
    // The model is not mutated until an explicit, valid commit.
    struct Editor {
        Value key=Value::X;
        char text[7]{};
        int size=0;
        bool active=false,invalid=false,selected=false;
        void begin(Value k,const CameraTuning& model){
            key=k;size=0;active=true;invalid=false;selected=false;
            int n=model.read(k);
            const int whole=decimal(k)?n/100:n;
            if(whole>=100)text[size++]=char('0'+whole/100);
            if(whole>=10)text[size++]=char('0'+whole/10%10);
            text[size++]=char('0'+whole%10);
            if(decimal(k)){
                text[size++]='.';
                text[size++]=char('0'+n/10%10);
                text[size++]=char('0'+n%10);
            }
            text[size]=0;selected=true;
        }
        void erase(){
            if(!active)return;
            if(selected)size=0;
            else if(size)--size;
            text[size]=0;invalid=selected=false;
        }
        bool append(char c){
            if(!active)return false;
            if(c==',')c='.';
            if((c<'0'||c>'9') && (c!='.'||!decimal(key)))return false;
            if(selected)erase();
            int dot=-1;
            for(int i=0;i<size;++i)if(text[i]=='.')dot=i;
            if(dot>=0&&(c=='.'||size-dot>2))return false;
            if(dot<0&&c!='.'&&size>=(decimal(key)?2:3))return false;
            if(size>=int(sizeof(text))-1)return false;
            text[size++]=c;text[size]=0;invalid=false;return true;
        }
        bool commit(CameraTuning& model){
            if(!active)return false;
            int n=0,digits=0,places=-1;
            for(int i=0;i<size;++i){
                if(text[i]=='.'){places=0;continue;}
                n=n*10+text[i]-'0';++digits;
                if(places>=0)++places;
            }
            if(decimal(key))n*=places<=0?100:places==1?10:1;
            if(!digits||clamp(key,n)!=n){invalid=true;return false;}
            model.set(key,n);active=false;return true;
        }
    };
};
}
