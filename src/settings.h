typedef struct {u32 version,split; Scheme groups[2];} Settings;
static int loaded,dirty,retry,save_error;
static void copy_scheme(Scheme *to,const Scheme *from){
    for(int i=0;i<3;i++){
        to->point[i].sec=i?from->point[i].sec:LONGEST;
        for(int j=0;j<3;j++)to->point[i].rgb[j]=from->point[i].rgb[j];
    }
}
static int restore(const Settings *s){
    if(s->version!=1 || s->split>1 || !valid_scheme(&s->groups[0]) || !valid_scheme(&s->groups[1]))return 0;
    separate=s->split;
    for(int i=0;i<2;i++)copy_scheme(&schemes[i],&s->groups[i]);
    return 1;
}
static u32 settings_io(int write){
    char path[64];
    const char *mount=forge_fs_getSaveDataMountPoint();
    int n=0;
    if(mount)while(n<32 && mount[n])n++;
    if(!n || n==32)return 1;
    *put(put(path,mount),":/effect_timer.bin")=0;
    Settings data;
    u32 f=0,rc=fs_open(&f,path,write?6:1);
    if((rc&0x3fffff)==0x202){
        if(!write)return 0;
        rc=_ZN2nn2fs10CreateFileEPKcx(path,sizeof data);
        if(!rc)rc=fs_open(&f,path,6);
    }
    if(rc)return rc;
    if(write){
        static const int flush=1;
        data.version=1; data.split=separate;
        for(int i=0;i<2;i++)copy_scheme(&data.groups[i],&schemes[i]);
        rc=_ZN2nn2fs11SetFileSizeENS0_10FileHandleEx(f,sizeof data);
        if(!rc)rc=_ZN2nn2fs9WriteFileENS0_10FileHandleExPKvjRKNS0_11WriteOptionE(f,0,&data,sizeof data,&flush);
    }else{
        long long size=0;
        rc=_ZN2nn2fs11GetFileSizeEPxNS0_10FileHandleE(&size,f);
        if(!rc && size==sizeof data){
            rc=_ZN2nn2fs8ReadFileENS0_10FileHandleExPvj(f,0,&data,sizeof data);
            if(!rc && !restore(&data))forge_log(2,"[effecttimer] invalid colors, using defaults");
        }
    }
    fs_close(f);
    return rc;
}
EXPORT void forge_onUpdate(void){
    if(retry){retry--;return;}
    if(loaded && (!dirty || --dirty))return;
    if(!(forge_fs_mountSaveData()&1)){retry=30;if(loaded)dirty=1;return;}
    u32 rc=settings_io(loaded);
    forge_fs_unmountSaveData();
    if(rc){
        if(!save_error)forge_log(2,"[effecttimer] settings error %x",rc);
        save_error=1;retry=120;if(loaded)dirty=1;
    }else{loaded=1;save_error=0;}
}

static void editor(int group){
    Scheme *s=&schemes[group];
    igPushID_Int(group);
    igTextUnformatted(group?"Debuffs":separate?"Buffs":"Buffs and debuffs",0);
    for(int i=0;i<3;i++){
        Point *p=&s->point[i];
        igPushID_Int(i);
        if(igColorEdit3("##color",p->rgb,1<<5))dirty=24;
        igSameLine(0,-1);
        if(!i)igTextUnformatted("Full time",0);
        else{
            igSetNextItemWidth(igGetFontSize()*9);
            int sec=p->sec;
            if(igInputInt(i==1?"seconds left":"seconds left, until it ends",&sec,1,10,0)){
                int min=i==2?0:s->point[2].sec+1;
                int max=i==1?LONGEST-1:s->point[1].sec-1;
                p->sec=sec<min?min:sec>max?max:sec;
                dirty=24;
            }
        }
        igPopID();
    }
    if(igButton(group?"Reset debuffs":"Reset colors and times",(V2){0,0})){
        copy_scheme(s,&defaults[group]);dirty=24;
    }
    igPopID();
}
EXPORT void forge_onImGuiRender(void){
    if(!igTreeNode_Str("Effect Timer"))return;
    if(save_error)igTextUnformatted("Settings unavailable. Retrying...",0);
    if(loaded){
        igTextUnformatted("The bar starts in the first color and reaches the others",0);
        igTextUnformatted("at the times next to them. Click a color to edit it.",0);
        editor(0);
        if(igCheckbox("Separate debuff colors and times",&separate))dirty=24;
        if(separate)editor(1);
    }
    igTreePop();
}
