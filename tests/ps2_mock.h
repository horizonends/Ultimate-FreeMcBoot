#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <zlib.h>
#include "../installer/backup_install.h"
#define CONSOLE_REGION_EUROPE 2
#define PS2_SYSTEM_TYPE_PS2 0
#define MC_TYPE_PS2 2
#define EEXTMGSIGNERR 0x101
#define SYS_UI_LBL_OK 0
#define SYS_UI_LBL_ERROR 1
#define SYS_UI_LBL_WAIT 2
#define SYS_UI_LBL_INSTALLING 3
#define SYS_UI_LBL_INFO 4
#define sceMcFileAttrReadable 1
#define sceMcFileAttrWriteable 2
#define sceMcFileAttrExecutable 4
#define sceMcFileAttrDupProhibit 8
#define sceMcFileAttrSubdir 16
#define sceMcFile0400 0x400
#define sceMcFileInfoAttr 1
#define sceMcResNoEntry -4
#define FIO_S_ISDIR S_ISDIR
#define DEBUG_PRINTF(...) fprintf(stderr,__VA_ARGS__)
typedef struct { unsigned int mode; } iox_stat_t;
typedef struct { unsigned int AttrFile; char EntryName[32]; } sceMcTblGetDir;
struct MCTools_McSpecData { unsigned short PageSize, BlockSize; int CardSize; };
struct UIMenu { int unused; };
struct UIDrawGlobal { int unused; };
int GetConsoleRegion(void);
int GetPs2Type(void);
int IsUnsupportedModel(void);
int MCToolsGetMCInfo(int,int,struct MCTools_McSpecData*);
int ShowMessageBox(int,int,int,int,const char*,int);
int fileXioGetStat(const char*,iox_stat_t*);
void WaitSema(int);
void SignalSema(int);
int mcOpen(int,int,const char*,int);
int mcRead(int,void*,int);
int mcWrite(int,const void*,int);
int mcClose(int);
int mcSync(int,int*,int*);
int mcMkDir(int,int,const char*);
int mcGetDir(int,int,const char*,unsigned,int,sceMcTblGetDir*);
int mcGetInfo(int,int,int*,int*,int*);
int mcSetFileInfo(int,int,const char*,sceMcTblGetDir*,int);
void DrawFileCopyProgressScreen(float);
void InitProgressScreen(int);
void DisplayOutOfSpaceMessage(unsigned int,unsigned int);
