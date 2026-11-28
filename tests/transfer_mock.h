#ifndef TRANSFER_MOCK_H
#define TRANSFER_MOCK_H
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <malloc.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>
#include <zlib.h>
#include "../installer/backup_install.h"
#include "../installer/lang.h"
#define MC_TYPE_PS2 2
#define sceMcFileAttrReadable 1
#define sceMcFileAttrWriteable 2
#define sceMcFileAttrExecutable 4
#define sceMcFileAttrDupProhibit 8
#define sceMcFileAttrFile 16
#define sceMcFileAttrSubdir 32
#define sceMcFileAttrClosed 128
#define sceMcFile0400 1024
#define sceMcFileInfoCreate 1
#define sceMcFileInfoModify 2
#define sceMcFileInfoAttr 4
#define FIO_S_ISDIR S_ISDIR
#define FIO_S_ISREG S_ISREG
typedef struct { unsigned char CreateDateTime[8],ModifyDateTime[8];uint32_t FileSizeByte;uint16_t AttrFile,Reserve1;uint32_t Reserve2,PdaAplNo;char EntryName[32]; } sceMcTblGetDir;
typedef struct { unsigned int mode,size,hisize; } iox_stat_t;
typedef struct { iox_stat_t stat;char name[256]; } iox_dirent_t;
struct MCTools_McSpecData { unsigned short PageSize,BlockSize;int CardSize; };
int mcSync(int,int*,int*);
int mcGetInfo(int,int,int*,int*,int*);
int mcOpen(int,int,const char*,int);
int mcRead(int,void*,int);
int mcWrite(int,void*,int);
int mcClose(int);
int mcGetDir(int,int,const char*,unsigned int,int,sceMcTblGetDir*);
int mcMkDir(int,int,const char*);
int mcFormat(int,int);
int mcSetFileInfo(int,int,const char*,sceMcTblGetDir*,int);
int MCToolsGetMCInfo(int,int,struct MCTools_McSpecData*);
int fileXioOpen(const char*,int,int);
int fileXioRead(int,void*,int);
int fileXioWrite(int,void*,int);
int fileXioClose(int);
int fileXioGetStat(const char*,iox_stat_t*);
int fileXioDopen(const char*);
int fileXioDread(int,iox_dirent_t*);
int fileXioDclose(int);
int fileXioDevctl(const char*,int,void*,unsigned int,void*,unsigned int);
int fileXioMkdir(const char*,int);
int fileXioRemove(const char*);
int fileXioRmdir(const char*);
int ShowMessageBox(int,int,int,int,const char*,int);
void WaitSema(int);
void SignalSema(int);
void InitProgressScreen(int);
void DrawFileCopyProgressScreen(float);
#endif
