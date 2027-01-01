// Effect Timer: a plugin for MHGU Recomp (Monster Hunter Generations Ultimate 1.4.0). A bar under each of the two status icons beside
// the hunter's health shows how much of the effect's time is left. (colors.h: the bar's colors. settings.h: the settings and their page)
// Offsets are offsets in the game's main module; T is where that module starts at run time.
#include "api.h"
#include "colors.h"
#include "settings.h"
static u32 T,owner,layout,instance,epoch,seen;
static void *native_plate,*native_draw;
static int valid(u32 p){return p>=0x08000000 && p<0xa8000000 && !(p&3);}
typedef struct {float left,full;} Timer;
static Timer timers[90],shown[2];
static float x,y;
static int ready;
static float longer(float a,float b){return a>b?a:b;}
// Native tables 0x1639250 and 0x16395b0. A chain can supply the same icon
// from multiple sources. Keep it until the last timed source runs out.
static float remaining(u32 p,int id){
#define V(i) F32(p,4*(i))
#define SONG(i) F32(p,0x29fc+4*(i))
    static const u16 single[54]={
        [5]=0xa08,[35]=0x9f5,[37]=0x9f0,[38]=0x9f1,[39]=0x9f3,[41]=0xacd
    };
    static const u8 songs[33]={
        [7]=0,[10]=3,[11]=4,[13]=8,[14]=11,[17]=12,[18]=13,[19]=14,
        [20]=15,[21]=16,[22]=17,[23]=18,[24]=19,[25]=20,
        [28]=25,[29]=28,[30]=23,[31]=27,[32]=24
    };
    if(id<54){
        switch(id){
        case 0:return longer(longer(V(0xa02),V(0xa05)),SONG(1));
        case 1:return longer(longer(V(0xa03),V(0xa06)),SONG(2));
        case 2:return longer(V(0xa20),SONG(9));
        case 3:return longer(V(0xa1f),SONG(10));
        case 4:return longer(V(0x4fb),SONG(7));
        case 6:return longer(longer(V(0xa0d),V(0x9f4)),SONG(21));
        case 17:return longer(SONG(12),V(0xacf));
        case 27:return longer(SONG(22),V(0xace));
        case 36:return longer(V(0xa75),V(0xa76));
        }
        if(id==7 || (id<=32 && songs[id]))return SONG(songs[id]);
        return single[id]?V(single[id]):0;
    }
    switch(id-54){
    case 0:case 1:case 2:{
        int n=*(volatile short *)(p+0x288c);
        return n>0?(n-1)*60.f+V(0xa24):0;
    }
    case 7:return V(0xa37);
    case 9:return V(0xa32);
    case 10:return V(0xa33);
    case 22:case 23:return V(0xa3b);
    case 24:case 25:return V(0xa3d);
    case 26:case 27:return V(0xa3f);
    case 28:case 29:return V(0xa3e);
    case 30:case 31:return V(0xa40);
    default:return 0;
    }
#undef SONG
#undef V
}
// Attack and defense from Demondrug, Armorskin and their mega versions: a number without a timer that stays until the hunter faints.
// These get a full bar. A boost with a timer on top of it (a seed, a powder, a song) shows its own time first.
static int lasting(u32 p,int id){
    return id==0?*(volatile signed char*)(p+0x2800)>0:id==1?*(volatile signed char*)(p+0x2801)>0:0;
}
static void track(Timer *a,float v,int reset){
    if(!(v>0 && v<1000000))v=0;
    if(reset || !v || v>a->left)a->full=v;
    a->left=v;
}
static void plate(u32 w){
    ((void(*)(u32))native_plate)(w);
    if(U32(w,0x54)||U32(w,0x50))return;
    u32 mgr=U32(T,0x1885b58),idx=U32(w,0x4c);
    if(!valid(mgr)||idx>=4)return;
    u32 p=U32(mgr,0x1c+4*idx);
    if(!valid(p)||((int(*)(u32))(T+0x27bcd0))(p)!=1)return;
    u32 l=U32(w,0x24),slot=U32(w,0x58);
    if(!valid(l)||slot>=U32(l,0x298)||!valid(U32(l,0xf8)))return;
    u32 inst=U32(U32(l,0xf8),4*slot);
    if(!valid(inst)||!valid(U32(inst,0xd8)))return;
    int reset=p!=owner || l!=layout || epoch-seen>120;
    owner=p;layout=l;instance=inst;seen=epoch;
    for(int i=0;i<90;i++)track(&timers[i],remaining(p,i),reset);
    for(int i=0;i<2;i++){
        u32 objidx=U32(T,0x189fe2c+8+4*i),id=U32(w,0xf0+i*12);
        shown[i].left=0;
        if(objidx>=6)continue;
        u32 o=U32(U32(inst,0xd8),4*objidx);
        if(!valid(o)||U32(o,0)!=T+0x178fcc8)continue;
        ((void(*)(u32,float))(T+0xa4ab2c))(o,188.f+34*i);
        if(U8(w,0xf8+i*12)&&id<(i?36:54)&&(U32(o,0x54)&1)){
            shown[i]=timers[id+(i?54:0)];
            if(!i && !(shown[i].left>0) && lasting(p,id))shown[i]=(Timer){1e9f,1e9f};
        }
    }
}
static void draw(u32 l,u32 ctx){
    ((void(*)(u32,u32))native_draw)(l,ctx);
    if(l!=layout || epoch-seen>2 || !valid(instance))return;
    if((U32(instance,0x54)&9)!=9)return;
    x=F32(instance,0x40)+188;y=F32(instance,0x44)-16;
    ready=1;
}
static float left,scale;   // where the game's 1280x720 picture for its displays starts on the screen, and its size there
static void rect(void *dl,float a,float b,float c,float d,u32 col){
    if(c>a && d>b)ImDrawList_AddRectFilled(dl,(V2){left+a*scale,b*scale},(V2){left+c*scale,d*scale},col,0,0);
}
static void meter(void *dl,float a,float b,Timer t,int slot){
    if(!(t.left>0 && t.full>=t.left))return;
    float f=t.left/t.full;
    u32 color=bar_color(t.left,t.full,slot);
    const u32 dark=0xd8101010;
    rect(dl,a-1,b+32,a+25,b+37,dark);
    rect(dl,a,b+33,a+longer(1,24*f),b+36,color);
}
EXPORT void forge_onImGuiFreeRender(void){
    epoch++;
    if(!ready)return;
    ready=0;
    u32 io=(u32)igGetIO_Nil(); void *dl=igGetBackgroundDrawList_Nil();
    if(!io||!dl)return;
    // On a screen wider than 16:9 the game's displays are 1280 wide and centered, or wider (the recomp's UIAnchor setting).
    float w=F32(io,8),h=F32(io,12),wide=1280;
    u32 render=U32(T,0x1838db0);
    if(render)render=U32(render,0);
    if(valid(render)&&U32(render,0x44bac8)>1280&&U32(render,0x44bac8)<=5120)wide=U32(render,0x44bac8);
    scale=w/1280<h/720?w/1280:h/720;
    left=(w-wide*scale)/2;
    if(left<0)left=0;
    for(int i=0;i<2;i++)meter(dl,x+i*34,y,shown[i],i);
}
EXPORT void forge_onLoad(u8 *p){
    ((u16*)p)[0]=1;((u16*)p)[1]=5;((u16*)p)[2]=0;*put((char*)p+6,"Effect Timer")=0;
}
EXPORT void forge_onInit(void){
    T=forge_mem_getMainTextAddr();
    if(U32(T,0x1639250)!=0x02080100 || U32(T,0x16395b0)!=0x0fff0000){
        forge_log(2,"[effecttimer] this is not version 1.4.0 of the game: the mod stays off");return;
    }
    forge_hook_create((void*)(T+0x63487c),plate,&native_plate);
    forge_hook_create((void*)(T+0x919cfc),draw,&native_draw);
    forge_log(1,"[effecttimer] v1.1 loaded");
}
