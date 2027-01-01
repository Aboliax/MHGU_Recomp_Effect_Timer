typedef struct { int sec; float rgb[3]; } Point;
typedef struct { Point point[3]; } Scheme;
#define RGB(r,g,b) {r/255.f,g/255.f,b/255.f}
#define BUFF {{{60,RGB(74,230,98)},{30,RGB(255,223,52)},{10,RGB(255,64,64)}}}
#define DEBUFF {{{60,RGB(158,125,255)},{30,RGB(255,100,191)},{10,RGB(255,135,50)}}}
static const Scheme defaults[2]={BUFF,DEBUFF};
static Scheme schemes[2]={BUFF,DEBUFF};
static u8 separate;

static int valid_scheme(const Scheme *s){
    int prev=86401;
    for(int j=0;j<3;j++){
        const Point *p=&s->point[j];
        if(p->sec<0 || p->sec>=prev)return 0;
        prev=p->sec;
        for(int c=0;c<3;c++)if(!(p->rgb[c]>=0 && p->rgb[c]<=1))return 0;
    }
    return 1;
}

// GU's two native status tables correspond to the buff and ailment slots.
static u32 bar_color(float ticks,int slot){
    const Point *p=schemes[slot && separate].point;
    float s=ticks/60.f;
    if(s<p[1].sec)p++;
    float t=s>=p[0].sec?0:s<=p[1].sec?1:(p[0].sec-s)/(p[0].sec-p[1].sec);
    u32 out=0xff000000;
    for(int i=0;i<3;i++){
        float v=p[0].rgb[i]*(1-t)+p[1].rgb[i]*t;
        out|=(u32)(v*255.f+0.5f)<<(8*i);
    }
    return out;
}
