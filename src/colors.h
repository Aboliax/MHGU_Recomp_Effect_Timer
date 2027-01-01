// A bar starts in the first color when the effect has its full time left, blends to the second and third color by the times set for them
// (seconds left) and keeps the third color until the effect ends. The first point's own seconds are not used: the file has room for them.
#define LONGEST 86400
typedef struct { int sec; float rgb[3]; } Point;
typedef struct { Point point[3]; } Scheme;
#define RGB(r,g,b) {r/255.f,g/255.f,b/255.f}
#define BUFF {{{LONGEST,RGB(74,230,98)},{30,RGB(255,223,52)},{10,RGB(255,64,64)}}}
#define DEBUFF {{{LONGEST,RGB(158,125,255)},{30,RGB(255,100,191)},{10,RGB(255,135,50)}}}
static const Scheme defaults[2]={BUFF,DEBUFF};
static Scheme schemes[2]={BUFF,DEBUFF};
static u8 separate;

static int valid_scheme(const Scheme *s){
    int prev=LONGEST;
    for(int j=0;j<3;j++){
        const Point *p=&s->point[j];
        if(j){
            if(p->sec<0 || p->sec>=prev)return 0;
            prev=p->sec;
        }
        for(int c=0;c<3;c++)if(!(p->rgb[c]>=0 && p->rgb[c]<=1))return 0;
    }
    return 1;
}

// GU's two native status tables correspond to the buff and ailment slots.
static u32 bar_color(float ticks,float full,int slot){
    const Point *p=schemes[slot && separate].point,*from=p,*to=p+1;
    float s=ticks/60.f,start=full/60.f;
    if(start<=p[1].sec)to=p+2;                                   // shorter than the second time: straight to the third color
    else if(s<=p[1].sec){from=p+1;to=p+2;start=p[1].sec;}
    float t=s<=to->sec?1:s>=start?0:(start-s)/(start-to->sec);
    u32 out=0xff000000;
    for(int i=0;i<3;i++){
        float v=from->rgb[i]*(1-t)+to->rgb[i]*t;
        out|=(u32)(v*255.f+0.5f)<<(8*i);
    }
    return out;
}
static u32 first_color(int slot){return bar_color(LONGEST*60.f,LONGEST*60.f,slot);}
