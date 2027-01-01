typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8; typedef unsigned long long u64;
typedef struct { u32 target, detour, original, ctx, ctxcell; u8 has_ctx, pad[3]; } Hook;
extern Hook forge_hook_create(void *target, void *detour, void **original);
extern u32 forge_mem_getMainTextAddr(void);
extern void forge_log(int level, const char *fmt, ...);
#define EXPORT __attribute__((visibility("default")))
#define SOFT __attribute__((pcs("aapcs")))   // (functions of the loader that take floats)
#define U8(p, o) (*(volatile u8 *)((p) + (o)))
#define U32(p, o) (*(volatile u32 *)((p) + (o)))
#define F32(p, o) (*(volatile float *)((p) + (o)))
static char *put(char *o, const char *s) { while (*s) *o++ = *s++; return o; }
typedef struct { float x, y; } V2;
extern SOFT void *igGetBackgroundDrawList_Nil(void);
extern SOFT void *igGetIO_Nil(void);
extern SOFT void ImDrawList_AddRectFilled(void *dl, V2 a, V2 b, u32 col, float rounding, int flags);
extern SOFT void ImDrawList_AddLine(void *dl, V2 a, V2 b, u32 col, float thickness);
extern u8 forge_fs_fileExists(const char *path);
extern u8 forge_fs_mountSaveData(void);
extern void forge_fs_unmountSaveData(void);
extern const char *forge_fs_getSaveDataMountPoint(void);
extern u32 _ZN2nn2fs8OpenFileEPNS0_10FileHandleEPKci(u32 *handle, const char *path, int mode);
extern u32 _ZN2nn2fs11GetFileSizeEPxNS0_10FileHandleE(long long *size, u32 handle);
extern u32 _ZN2nn2fs8ReadFileENS0_10FileHandleExPvj(u32 handle, long long offset, void *buf, u32 size);
extern u32 _ZN2nn2fs10CreateFileEPKcx(const char *path, long long size);
extern u32 _ZN2nn2fs11SetFileSizeENS0_10FileHandleEx(u32 handle, long long size);
extern u32 _ZN2nn2fs9WriteFileENS0_10FileHandleExPKvjRKNS0_11WriteOptionE(u32 handle, long long offset, const void *buf, u32 size, const int *option);
extern void _ZN2nn2fs9CloseFileENS0_10FileHandleE(u32 handle);
#define fs_open  _ZN2nn2fs8OpenFileEPNS0_10FileHandleEPKci
#define fs_close _ZN2nn2fs9CloseFileENS0_10FileHandleE
extern int igTreeNode_Str(const char *);
extern void igTreePop(void);
extern int igCheckbox(const char *,u8 *);
extern void igTextUnformatted(const char *,const char *);
extern void igPushID_Int(int);
extern void igPopID(void);
extern int igColorEdit3(const char *,float *,int);
extern int igInputInt(const char *,int *,int,int,int);
extern SOFT void igSetNextItemWidth(float);
extern SOFT void igSameLine(float,float);
extern SOFT int igButton(const char *,V2);
extern SOFT float igGetFontSize(void);
