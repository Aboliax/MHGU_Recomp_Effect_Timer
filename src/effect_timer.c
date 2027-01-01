// Effect Timer: a plugin for MHGU Recomp (Monster Hunter Generations Ultimate 1.4.0). Shows every status icon beside the hunter's
// name at once, each with a bar for the time left, or an infinity sign. (colors.h: the bar's colors. settings.h: the settings and their page)
// Offsets are offsets in the game's main module; T is where that module starts at run time.
#include "api.h"
#include "colors.h"
#include "settings.h"
static u32 T,owner,layout,instance,epoch,seen;
static void *native_plate,*native_draw,*native_pick;
static int valid(u32 p){return p>=0x08000000 && p<0xa8000000 && !(p&3);}
static float longer(float a,float b){return a>b?a:b;}

// The game's two lists of status icons: buffs (54 rows) and ailments (36). A row is one cause. Rows that share an icon are chained;
// the game shows a chain once, by its first row.
enum {BUFFS=54,ROWS=90,MOST=16};
typedef struct {u8 kind,role,next,icon;u32 unused,mask,mask2;} Row;   // role 0: alone or last, 1: first of a chain, 2: later in a chain
static const Row *row(int id){return id<BUFFS?(Row*)(T+0x1639250)+id:(Row*)(T+0x16395b0)+(id-BUFFS);}
static u32 causes[7];   // what is on the hunter now: kind 0 = words 0 and 1, kind 1 = words 2 and 3, kind 2 = word 4, kind 3 = word 5, kind 4 = the byte in word 6
static int capture;
static void pick(u32 *now,u32 *c,u32 list,int n){   // the game chooses the icon to show: the one place where all causes are together
    if(capture)for(int i=0;i<7;i++)causes[i]=i<6?c[i]:*(u8*)&c[6];
    ((void(*)(u32*,u32*,u32,int))native_pick)(now,c,list,n);
}

// The hunter's timer behind each cause, as an index of floats (60 a second). 0: no timer.
static const u16 timer0[32]={[4]=0xa02,[5]=0xa03,[6]=0xa32,[9]=0xa1f,[10]=0xa20,[11]=0xa37,[13]=0x4fb,[14]=0xa08,[17]=0xa0d,[19]=0xa33,[24]=0xa75};
static const u16 timer1[32]={[3]=0x9f0,[4]=0x9f1,[5]=0x9f3,[6]=0x9f4,[7]=0x9f5,[8]=0xa0b,[13]=0xacd,[15]=0xa05,[16]=0xa06,[17]=0xa07,[22]=0xace,[29]=0xa76,[30]=0xacf};
static const u16 timer2[32]={0xa3b,0xa3b,0xa3d,0xa3d,0xa3e,0xa3e,0xa3f,0xa3f,0xa40,0xa40,0xa30,0xa31,[13]=0xa71,[14]=0xa59,[15]=0xa59,[16]=0xa59,[26]=0xa62,[27]=0xa64};
static const u8 songs[26]={0,1,2,3,4,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,27,28};
static float longest(u32 p,u32 on,const u16 *t){
    float v=0;
    for(int i=0;i<32;i++)if(on>>i&1 && t[i])v=longer(v,F32(p,4*t[i]));
    return v;
}
// Is this cause on the hunter? Its time left goes to *v.
static int active(u32 p,const Row *r,float *v){
    u32 on,on2=0;
    *v=0;
    switch(r->kind){
    case 0:
        on=causes[0]&r->mask;on2=causes[1]&r->mask2;
        *v=longer(longest(p,on,timer0),longest(p,on2,timer1));
        if(on&0x840001){   // poison: whole minutes and the rest
            int n=*(volatile short*)(p+0x288c);
            if(n>0)*v=(n-1)*60.f+F32(p,4*0xa24);
        }
        break;
    case 1:on=causes[2]&r->mask;on2=causes[3]&r->mask2;break;
    case 2:on=causes[4]&r->mask;*v=longest(p,on,timer2);break;
    case 3:
        on=causes[5]&r->mask;
        for(int i=0;i<26;i++)if(on>>i&1)*v=longer(*v,F32(p,0x29fc+4*songs[i]));
        break;
    case 4:on=causes[6]>>(r->mask&31)&1;break;
    default:on=0;
    }
    if(!(*v>0 && *v<1000000))*v=0;
    return on||on2;
}

typedef struct {float left,full;} Timer;
typedef struct {Timer time;u8 icon,ailment,endless;} Status;
static Timer timers[ROWS];
static Status shown[MOST];
static int count;
static void track(Timer *a,float v,int reset){
    if(reset || !v || v>a->left)a->full=v;
    a->left=v;
}
static void collect(u32 p,int reset){
    count=0;
    for(int id=0;id<ROWS;id++){
        const Row *first=row(id),*r=first;
        if(first->role==2)continue;
        int list=id<BUFFS?0:BUFFS,size=id<BUFFS?BUFFS:ROWS-BUFFS,on=0;
        float v=0,t;
        for(int n=0;n<size;n++){
            on|=active(p,r,&t);v=longer(v,t);
            if(!r->role || r->next>=size)break;
            r=row(list+r->next);
            if(r->role==1)break;
        }
        if(!on)v=0;
        track(&timers[id],v,reset);
        // A buff without any timer stays until something ends it. An ailment without one is for the hunter to shake off: only its icon.
        if(on && count<MOST)shown[count++]=(Status){timers[id],first->icon,id>=BUFFS,id<BUFFS && !(v>0)};
    }
}

// The game has two icon pictures in the name plate. Ours: the first one shows the first effect, the second stays hidden and the
// other effects are drawn as copies of the first. A copy needs its own corner points (the record at 0xbc), which the game
// keeps a list of, so the copies stay in one place for good.
enum {PITCH=30,OBJECT=0x200};
static u32 copies[MOST-1][OBJECT/4];
static u32 template_object;
static void plate(u32 w){
    int mine=0;
    u32 p=0,l=0,inst=0;
    if(!U32(w,0x54)&&!U32(w,0x50)){
        u32 mgr=U32(T,0x1885b58),idx=U32(w,0x4c);
        if(valid(mgr)&&idx<4){
            p=U32(mgr,0x1c+4*idx);
            mine=valid(p)&&((int(*)(u32))(T+0x27bcd0))(p)==1;
        }
    }
    if(mine)for(int i=0;i<7;i++)causes[i]=0;
    capture=mine;
    ((void(*)(u32))native_plate)(w);
    capture=0;
    if(!mine)return;
    l=U32(w,0x24);
    u32 slot=U32(w,0x58);
    if(!valid(l)||slot>=U32(l,0x298)||!valid(U32(l,0xf8)))return;
    inst=U32(U32(l,0xf8),4*slot);
    if(!valid(inst)||!valid(U32(inst,0xd8)))return;
    u32 o[2],index[2];
    for(int i=0;i<2;i++){
        index[i]=U32(T,0x189fe2c+8+4*i);
        if(index[i]>=6)return;
        o[i]=U32(U32(inst,0xd8),4*index[i]);
        if(!valid(o[i])||U32(o[i],0)!=T+0x178fcc8)return;
    }
    int reset=p!=owner || l!=layout || epoch-seen>120;
    owner=p;layout=l;instance=inst;seen=epoch;template_object=o[0];
    collect(p,reset);
    ((void(*)(u32,float))(T+0xa4ab2c))(o[0],188.f);
    void (*show)(u32,u32,u32,int)=(void*)(T+0x56e530);
    if(count)((void(*)(u32,u32,u32,u32,u32))(T+0x56e6a8))(w,slot,index[0],6,shown[0].icon);
    show(w,slot,index[0],count>0);
    show(w,slot,index[1],0);
}
static float x,y;
static int ready;
static void draw(u32 l,u32 ctx){
    ((void(*)(u32,u32))native_draw)(l,ctx);
    if(l!=layout || epoch-seen>2 || !valid(instance) || !(U8(l,0x148)&1))return;
    if((U32(instance,0x54)&9)!=9)return;
    x=F32(instance,0x40)+188;y=F32(instance,0x44)-16;
    ready=1;
    u32 o=template_object;
    if(count<2 || !valid(o) || U32(o,0)!=T+0x178fcc8 || (U8(o,0x108)&0x30))return;
    for(int i=1;i<count;i++){
        u32 *c=copies[i-1],at=(u32)c;
        for(int j=0;j<0x11c/4;j++)if(j<0xbc/4||j>0xc8/4)c[j]=U32(o,4*j);
        c[0xc0/4]|=7u<<24;                                                   // the corner points are written again
        F32(at,0x40)+=PITCH*i*F32(o,0x10);                                   // (0x10: the picture's matrix, 0x40: its place)
        ((void(*)(u32,u32,u32,float*))(T+0x560918))(0,6,shown[i].icon,(float*)&c[0x10c/4]);
        ((void(*)(u32,u32))(T+0xa4e628))(at,ctx);
        ((void(*)(u32,u32))(T+0xa4fc9c))(at,ctx);
        ((void(*)(u32,u32))(T+0xa4eddc))(at,ctx);
    }
}
static float left,scale;   // where the game's 1280x720 picture for its displays starts on the screen, and its size there
static void rect(void *dl,float a,float b,float c,float d,u32 col){
    if(c>a && d>b)ImDrawList_AddRectFilled(dl,(V2){left+a*scale,b*scale},(V2){left+c*scale,d*scale},col,0,0);
}
// An infinity sign, 15 x 6 around the middle of the place for the bar.
static void endless(void *dl,float a,float b,u32 color){
    static const signed char half[9][2]={{0,0},{25,50},{50,88},{75,100},{100,80},{110,0},{100,-80},{75,-100},{50,-88}};
    for(int pass=0;pass<2;pass++)for(int side=-1;side<2;side+=2)for(int i=0;i<9;i++){
        const signed char *p=half[i],*q=half[(i+1)%9];
        ImDrawList_AddLine(dl,
            (V2){left+(a+12+side*p[0]*.066f)*scale,(b+35.5f-p[1]*.027f)*scale},
            (V2){left+(a+12+side*q[0]*.066f)*scale,(b+35.5f-q[1]*.027f)*scale},
            pass?color:0xff101010,(pass?1.3f:3.2f)*scale);
    }
}
static void meter(void *dl,float a,float b,const Status *s){
    if(s->endless){endless(dl,a,b,first_color(s->ailment));return;}
    Timer t=s->time;
    if(!(t.left>0 && t.full>=t.left))return;
    float f=t.left/t.full;
    rect(dl,a-1,b+32,a+25,b+37,0xd8101010);
    rect(dl,a,b+33,a+longer(1,24*f),b+36,bar_color(t.left,t.full,s->ailment));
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
    for(int i=0;i<count;i++)meter(dl,x+i*PITCH,y,&shown[i]);
}
EXPORT void forge_onLoad(u8 *p){
    ((u16*)p)[0]=1;((u16*)p)[1]=5;((u16*)p)[2]=0;*put((char*)p+6,"Effect Timer")=0;
}
EXPORT void forge_onInit(void){
    T=forge_mem_getMainTextAddr();
    if(U32(T,0x1639250)!=0x02080100 || U32(T,0x16395b0)!=0x0fff0000){
        forge_log(2,"[effecttimer] this is not version 1.4.0 of the game: the mod stays off");return;
    }
    forge_hook_create((void*)(T+0x634d00),pick,&native_pick);
    forge_hook_create((void*)(T+0x63487c),plate,&native_plate);
    forge_hook_create((void*)(T+0x919cfc),draw,&native_draw);
    forge_log(1,"[effecttimer] v1.2 loaded");
}
