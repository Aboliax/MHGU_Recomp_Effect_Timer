// Checks bar_color: gcc -w tests/colors.c -o colors && ./colors
#include <stdio.h>
typedef unsigned u32; typedef unsigned char u8;
#include "../src/colors.h"
static int bad;
static u32 mix(const float*a,const float*b,float t){u32 o=0xff000000;for(int i=0;i<3;i++)o|=(u32)((a[i]*(1-t)+b[i]*t)*255.f+.5f)<<(8*i);return o;}
static void is(const char*n,float left,float full,int slot,int a,int b,float t){
    Scheme*s=&schemes[slot&&separate];u32 w=mix(s->point[a].rgb,s->point[b].rgb,t),g=bar_color(left*60,full*60,slot);
    int d=0;for(int i=0;i<3;i++){int e=(int)(w>>8*i&255)-(int)(g>>8*i&255);if(e>1||e<-1)d=1;}
    printf("%s %s %08x\n",d?"FAIL":"ok  ",n,g);bad|=d;
}
int main(){
    is("600 s buff, full",600,600,0,0,0,0); is("half way to 30",315,600,0,0,1,.5f); is("at 30",30,600,0,1,1,0);
    is("at 20",20,600,0,1,2,.5f); is("at 10",10,600,0,2,2,0); is("at 1",1,600,0,2,2,0);
    is("60 s buff, full",60,60,0,0,0,0); is("20 s, full",20,20,0,0,0,0); is("20 s, 15 left",15,20,0,0,2,.5f);
    is("20 s, 10 left",10,20,0,2,2,0); is("8 s, full",8,8,0,2,2,0); is("no limit",1e9f/60,1e9f/60,0,0,0,0);
    separate=1; is("ailment full",120,120,1,0,0,0); is("ailment at 30",30,120,1,1,1,0);
    Scheme s=defaults[0]; if(!valid_scheme(&s))bad=1; s.point[0].sec=60; if(!valid_scheme(&s))bad=1; s.point[1].sec=90; if(!valid_scheme(&s))bad=1;
    s.point[1].sec=10; if(valid_scheme(&s))bad=1;
    puts(bad?"FAIL":"PASS"); return bad;
}
