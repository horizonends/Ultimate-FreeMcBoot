#include "ps2_mock.h"
#include "progress_number_actual.inc"
#include "../installer/backup_manifest.h"
#ifdef DVD_BUILD
#include "../installer/dvd_payload.h"
#endif

static int region=CONSOLE_REGION_EUROPE, unsupported, megabytes=8, binding_fail;
static int mock_page_size=512,case_count;
static int free_clusters=8000, short_write, corrupt_read, async_result;
static int writes, deletes, max_progress, progress_steps, flips, lock_count;
static int info_calls, fail_info_at, fail_info_request, fail_info_sync;
static int cleanup_fail, mkdir_fail, attrs_fail;
static int cleanup_delete_calls, cleanup_delete_result, query_request_error;
static int query_override = -1000;
static int query_wrong_name;
static char last_message[512];
static char card_root[512];
static const char *boot_name="osdmain.elf";
int InstallLockSema=1;
static struct UIMenu ProgressScreen;
static struct UIDrawGlobal UIDrawGlobal;
static int CopyProgressDisplayed;
#define PRG_SCREEN_ID_PROGRESS 1

static void UISetValue(struct UIMenu *menu,int id,int value) {
    assert(value==max_progress+1);
    assert(value<=100);
    assert(RenderProgressNumber(value/100.0f)==(unsigned int)value);
    max_progress=value; ++progress_steps;
}
static void UIDrawMenu(struct UIMenu *m,int a,int b,int c,int d) {}
static void SyncFlipFB(struct UIDrawGlobal *g) { ++flips; }
#include "progress_actual.inc"

int GetConsoleRegion(void) { return region; }
int GetPs2Type(void) { return PS2_SYSTEM_TYPE_PS2; }
int IsUnsupportedModel(void) { return unsupported; }
int MCToolsGetMCInfo(int p,int s,struct MCTools_McSpecData *v) {
    v->PageSize=mock_page_size; v->CardSize=megabytes*2048; return 0;
}
int ShowMessageBox(int a,int b,int c,int d,const char *s,int title) {
    snprintf(last_message,sizeof(last_message),"%s",s); return 0;
}
int fileXioGetStat(const char *p,iox_stat_t *v) {
    struct stat st; if (stat(p,&st)) return -errno; v->mode=st.st_mode; return 0;
}
void WaitSema(int n) { assert(lock_count==0); ++lock_count; }
void SignalSema(int n) { assert(lock_count==1); --lock_count; }
int BindBackupKELF(void *buf,unsigned int size,unsigned char p,unsigned char s) {
    unsigned char *data=buf; unsigned int i;
    assert((size==78736 || size==128) && p<=1 && s==0);
    if(binding_fail==1 || (binding_fail==2 && size==128)) return -EIO;
    if(size==128) memcpy(data+0x28,BackupDVDDownloadKeys,32);
    for(i=0x28;i<0x48;++i) data[i]^=0xA5; /* Simulated per-card binding. */
    return 1;
}
const char *GetRequiredBackupBootName(void) { return boot_name; }
static void card_path(char *out,size_t n,const char *name) {
    assert(name[0]!='/' && !strchr(name,':') && !strstr(name,".."));
    snprintf(out,n,"%s/%s",card_root,name);
}
int mcGetDir(int p,int s,const char *name,unsigned mode,int maxent,sceMcTblGetDir *entry) {
    char path[768]; struct stat st;
    assert(p<=1 && s==0 && mode==0 && maxent==1 && name[0]=='/');
    assert(((unsigned long)entry & 63)==0);
    ++deletes;
    if(query_request_error) return query_request_error;
    if(cleanup_fail) { async_result=cleanup_fail; return 0; }
    if(query_override!=-1000) { async_result=query_override; return 0; }
    card_path(path,sizeof(path),name+1);
    if(stat(path,&st)) { assert(errno==ENOENT); async_result=0; return 0; }
    entry->AttrFile=S_ISDIR(st.st_mode)?sceMcFileAttrSubdir:0;
    snprintf(entry->EntryName,sizeof(entry->EntryName),"%s",query_wrong_name?"WRONG":name+1);
    async_result=1; return 0;
}
static int DeleteFolder(const char *path) {
    assert(!strncmp(path,"mc0:/",5) || !strncmp(path,"mc1:/",5));
    assert(!strstr(path,"..")); ++cleanup_delete_calls; return cleanup_delete_result;
}
#include "cleanup_actual.inc"
int mcOpen(int p,int s,const char *name,int flags) {
    char path[768]; card_path(path,sizeof(path),name);
    async_result=open(path,flags,0600); if(async_result<0) async_result=-errno; return 0;
}
int mcRead(int fd,void *buf,int count) {
    async_result=read(fd,buf,count);
    if(corrupt_read && async_result>0) { ((unsigned char*)buf)[0]^=1; corrupt_read=0; }
    return 0;
}
int mcWrite(int fd,const void *buf,int count) {
    ++writes; async_result=write(fd,buf,short_write?count-1:count); return 0;
}
int mcClose(int fd) { async_result=close(fd); return 0; }
int mcSync(int mode,int *command,int *result) { if(result)*result=async_result; return 0; }
int mcMkDir(int p,int s,const char *name) {
    char path[768]; card_path(path,sizeof(path),name);
    if(mkdir_fail) { async_result=mkdir_fail; return 0; }
    async_result=mkdir(path,0700); if(async_result<0) async_result=-errno; return 0;
}
int mcGetInfo(int p,int s,int *type,int *freecount,int *formatted) {
    ++info_calls;
    if(info_calls==fail_info_at) {
        if(fail_info_request) return fail_info_request;
        *type=MC_TYPE_PS2; *freecount=free_clusters; *formatted=1;
        async_result=fail_info_sync; return 0;
    }
    *type=MC_TYPE_PS2; *freecount=free_clusters; *formatted=1; async_result=0; return 0;
}
int mcSetFileInfo(int p,int s,const char *name,sceMcTblGetDir *attrs,int flags) {
    assert(!strcmp(name,"BEEXEC-SYSTEM"));
    assert(attrs->AttrFile&sceMcFileAttrDupProhibit); async_result=attrs_fail; return 0;
}
void InitProgressScreen(int label) { CopyProgressDisplayed=max_progress=progress_steps=flips=0; }
void DisplayOutOfSpaceMessage(unsigned int a,unsigned int r) { assert(a<r); }

static void reset(const char *base,const char *name) {
    case_count++;
    ReleaseBackupInstallation();
    snprintf(card_root,sizeof(card_root),"%s/%s",base,name); assert(!mkdir(card_root,0700));
    region=CONSOLE_REGION_EUROPE; unsupported=binding_fail=short_write=corrupt_read=0;
    megabytes=8;mock_page_size=512; free_clusters=8000; writes=deletes=0; InitProgressScreen(0);
    boot_name="osdmain.elf"; assert(lock_count==0);
    info_calls=fail_info_at=fail_info_request=fail_info_sync=0;
    cleanup_fail=mkdir_fail=attrs_fail=0; last_message[0]=0;
    cleanup_delete_calls=cleanup_delete_result=query_request_error=query_wrong_name=0;
    query_override=-1000;
}
static void verify_failure(int result,const char *stage,const char *path,int raw_error) {
    char code[48];
    assert(result<0 && lock_count==0);
    ReportBackupInstallationError(result);
    assert(strstr(last_message,stage));
    if(path) assert(strstr(last_message,path));
    snprintf(code,sizeof(code),"Error: %d",raw_error);
    assert(strstr(last_message,code));
}
static void verify_files(void) {
    unsigned int i,j; unsigned char a[32768],b[32768]; size_t n,m;
    char source[768],target[768]; FILE *s,*t;
    for(i=0;i<BACKUP_FILE_COUNT;++i) {
        snprintf(source,sizeof(source),"INSTALL/%s",BackupFiles[i].path);
        card_path(target,sizeof(target),BackupFiles[i].path);
        s=fopen(source,"rb"); t=fopen(target,"rb"); assert(s && t);
        j=0;
        while((n=fread(a,1,sizeof(a),s))>0) {
            m=fread(b,1,sizeof(b),t); assert(m==n);
            if(!strcmp(BackupFiles[i].path,"SYS-CONF/endvdpl.irx") && j==0)
                memcpy(a+0x28,BackupDVDDownloadKeys,32);
            if((!strcmp(BackupFiles[i].path,"BEEXEC-SYSTEM/osdmain.elf") ||
                !strcmp(BackupFiles[i].path,"SYS-CONF/endvdpl.irx")) && j==0)
                for(m=0x28;m<0x48;++m) a[m]^=0xA5;
            assert(!memcmp(a,b,n)); j+=n;
        }
        assert(fgetc(t)==EOF); fclose(s); fclose(t);
    }
}
int main(int argc,char **argv) {
    char path[768]; FILE *f; int original,result;
    assert(argc==2);
    reset(argv[1],"cleanup-missing-after-format");
    /* Legacy getstat can report success with invalid metadata for a missing
       entry. The old check then produces the user's exact ENOTDIR error. */
    iox_stat_t legacy_stat={0};
    assert(!FIO_S_ISDIR(legacy_stat.mode) && ENOTDIR==20);
    assert(RemoveBackupTargetFolder(0,"APPS")==0 && !cleanup_delete_calls);
    reset(argv[1],"cleanup-missing-native-error"); query_override=sceMcResNoEntry;
    assert(RemoveBackupTargetFolder(0,"APPS")==0 && !cleanup_delete_calls);
    reset(argv[1],"cleanup-existing-dir");
    card_path(path,sizeof(path),"APPS"); assert(!mkdir(path,0700));
    assert(RemoveBackupTargetFolder(0,"APPS")==0 && cleanup_delete_calls==1);
    reset(argv[1],"cleanup-real-file");
    card_path(path,sizeof(path),"APPS"); f=fopen(path,"wb"); assert(f); fclose(f);
    assert(RemoveBackupTargetFolder(0,"APPS")==-ENOTDIR && !cleanup_delete_calls);
    reset(argv[1],"cleanup-request-error"); query_request_error=-42;
    assert(RemoveBackupTargetFolder(0,"APPS")==-42 && !cleanup_delete_calls);
    reset(argv[1],"cleanup-driver-error"); cleanup_fail=-90;
    assert(RemoveBackupTargetFolder(0,"APPS")==-90 && !cleanup_delete_calls);
    reset(argv[1],"cleanup-invalid-targets");
    assert(RemoveBackupTargetFolder(0,"unrelated-save")==-EPERM);
    assert(RemoveBackupTargetFolder(0,"APPS/..")==-EPERM);
    assert(RemoveBackupTargetFolder(2,"APPS")==-EINVAL);
    assert(RemoveBackupTargetFolder(0,NULL)==-EINVAL && !deletes && !cleanup_delete_calls);
    reset(argv[1],"cleanup-deletion-error");
    card_path(path,sizeof(path),"APPS"); assert(!mkdir(path,0700)); cleanup_delete_result=-5;
    assert(RemoveBackupTargetFolder(0,"APPS")==-5 && cleanup_delete_calls==1);
    reset(argv[1],"cleanup-mismatched-entry");
    card_path(path,sizeof(path),"APPS"); assert(!mkdir(path,0700)); query_wrong_name=1;
    assert(RemoveBackupTargetFolder(0,"APPS")==-EIO && !cleanup_delete_calls);
    reset(argv[1],"wrong-region"); region=0;
    assert(PrepareBackupInstallation(0,0)<0 && !writes && !deletes);
    reset(argv[1],"late-slim"); unsupported=1;
    assert(PrepareBackupInstallation(0,0)<0 && !writes && !deletes);
    reset(argv[1],"wrong-card"); megabytes=4;
    assert(PrepareBackupInstallation(0,0)<0 && !writes && !deletes);
    reset(argv[1],"bad-source");
#ifdef DVD_BUILD
    unsigned int resource_size;
    unsigned char *mutable_resource=(unsigned char *)DVDGetResource("INSTALL/APPS/APPS.icn", &resource_size);
    assert(mutable_resource && resource_size);
    original=mutable_resource[0]; mutable_resource[0]^=1;
    assert(PrepareBackupInstallation(0,0)<0 && !writes && !deletes);
    mutable_resource[0]=original;
#else
    f=fopen("INSTALL/APPS/APPS.icn","r+b"); assert(f);
    original=fgetc(f); rewind(f); fputc(original^1,f); fclose(f);
    assert(PrepareBackupInstallation(0,0)<0 && !writes && !deletes);
    f=fopen("INSTALL/APPS/APPS.icn","r+b"); assert(f); fputc(original,f); fclose(f);
#endif
    reset(argv[1],"bad-magicgate"); binding_fail=1;
    assert(PrepareBackupInstallation(0,0)<0 && !writes && !deletes);
    reset(argv[1],"bad-dvd-binding"); binding_fail=2;
    assert(PrepareBackupInstallation(0,0)<0 && !writes && !deletes);
    reset(argv[1],"no-space"); free_clusters=10;
    assert(!PrepareBackupInstallation(0,0));
    assert(PerformBackupInstallation(0,0)==-ENOSPC && !writes && !deletes);
    reset(argv[1],"wrong-slot"); assert(!PrepareBackupInstallation(0,0));
    result=PerformBackupInstallation(1,0);
    verify_failure(result,"Check prepared MagicGate loaders",NULL,-EEXTMGSIGNERR);
    assert(!writes && !deletes);
    reset(argv[1],"card-status-request"); fail_info_at=1; fail_info_request=-42;
    assert(!PrepareBackupInstallation(0,0)); result=PerformBackupInstallation(0,0);
    verify_failure(result,"Read card status before folder setup",NULL,-42);
    assert(!writes && !deletes && !progress_steps);
    reset(argv[1],"card-status-sync"); fail_info_at=1; fail_info_sync=-90;
    assert(!PrepareBackupInstallation(0,0)); result=PerformBackupInstallation(0,0);
    verify_failure(result,"Read card status before folder setup",NULL,-90);
    assert(strstr(last_message,"Driver: -90") && !writes && !deletes && !progress_steps);
    reset(argv[1],"target-cleanup"); cleanup_fail=-6;
    assert(!PrepareBackupInstallation(0,0)); result=PerformBackupInstallation(0,0);
    verify_failure(result,"Check/remove existing target folder","APPS",-6);
    assert(!writes && !progress_steps);
    reset(argv[1],"second-card-status-request"); fail_info_at=2; fail_info_request=-43;
    assert(!PrepareBackupInstallation(0,0)); result=PerformBackupInstallation(0,0);
    verify_failure(result,"Read card status after folder cleanup",NULL,-43);
    assert(!writes && !progress_steps);
    reset(argv[1],"second-card-status-sync"); fail_info_at=2; fail_info_sync=-12;
    assert(!PrepareBackupInstallation(0,0)); result=PerformBackupInstallation(0,0);
    verify_failure(result,"Read card status after folder cleanup",NULL,-12);
    assert(!writes && !progress_steps);
    reset(argv[1],"target-mkdir"); mkdir_fail=-5;
    assert(!PrepareBackupInstallation(0,0)); result=PerformBackupInstallation(0,0);
    verify_failure(result,"Create target folder","APPS",-5);
    assert(!writes && !progress_steps);
    reset(argv[1],"target-attributes"); attrs_fail=-5;
    assert(!PrepareBackupInstallation(0,0)); result=PerformBackupInstallation(0,0);
    verify_failure(result,"Set Free McBoot folder attributes","BEEXEC-SYSTEM",-5);
    assert(!writes && !progress_steps);
    reset(argv[1],"normal");
    snprintf(path,sizeof(path),"%s/unrelated-save",card_root);
    f=fopen(path,"wb"); assert(f); fputs("keep me",f); fclose(f);
    assert(!rename("INSTALL","VERIFY_ONLY"));
    assert(!PrepareBackupInstallation(0,0)); assert(!PerformBackupInstallation(0,0));
    assert(!rename("VERIFY_ONLY","INSTALL"));
    assert(writes>38 && deletes==6 && max_progress==100 && progress_steps==100 && flips==500);
    verify_files(); assert(access(path,F_OK)==0);
    reset(argv[1],"early-pal"); boot_name="osd130.elf";
    assert(!rename("INSTALL","VERIFY_ONLY"));
    assert(!PrepareBackupInstallation(1,0)); assert(!PerformBackupInstallation(1,0));
    assert(!rename("VERIFY_ONLY","INSTALL"));
    card_path(path,sizeof(path),"BEEXEC-SYSTEM/osd130.elf"); assert(access(path,F_OK)==0);
    verify_files(); assert(max_progress==100 && flips==500);
    reset(argv[1],"short-write"); short_write=1;
    assert(!PrepareBackupInstallation(0,0)); result=PerformBackupInstallation(0,0);
    verify_failure(result,"Write card file","APPS/APPS.icn",-EIO);
    assert(max_progress<100);
    reset(argv[1],"readback-mismatch"); corrupt_read=1;
    assert(!PrepareBackupInstallation(0,0)); result=PerformBackupInstallation(0,0);
    verify_failure(result,"Compare card file with backup","APPS/APPS.icn",-EIO);
    assert(max_progress<100);
    reset(argv[1],"reprepare-after-format");
    assert(!PrepareBackupInstallation(0,0));
    /* Two validations/bindings reproduce the menu's pre/post-format sequence.
       This is a host simulation, not a hardware format/authentication test. */
    assert(!PrepareBackupInstallation(0,0)); assert(!PerformBackupInstallation(0,0));
    verify_files(); assert(max_progress==100 && flips==500);
    for(int mb=16;mb<=128;mb*=2){
        char name[40];snprintf(name,sizeof(name),"normal-%dMB",mb);reset(argv[1],name);
        megabytes=mb;free_clusters=mb*1024-256;
        assert(!PrepareBackupInstallation(0,0) && !writes && !deletes);
        assert(!PerformBackupInstallation(0,0));verify_files();
        assert(deletes==6 && max_progress==100 && progress_steps==100 && flips==500);
    }
    reset(argv[1],"over-capacity-range");megabytes=4096;
    assert(PrepareBackupInstallation(0,0)<0 && !writes && !deletes);
    reset(argv[1],"invalid-page-size");mock_page_size=1024;
    assert(PrepareBackupInstallation(0,0)<0 && !writes && !deletes);
    reset(argv[1],"zero-capacity");megabytes=0;
    assert(PrepareBackupInstallation(0,0)<0 && !writes && !deletes);
    reset(argv[1],"128MB-no-magicgate");megabytes=128;binding_fail=1;
    assert(PrepareBackupInstallation(0,0)<0 && !writes && !deletes);
    reset(argv[1],"128MB-full-card");megabytes=128;free_clusters=10;
    assert(!PrepareBackupInstallation(0,0));
    assert(PerformBackupInstallation(0,0)==-ENOSPC && !writes && !deletes);
    assert(lock_count==0 && case_count==38);
    puts("PASS: 38 cases; normal installations on 8/16/32/64/128MB, capacity/authentication/free-space safeguards, exact payload, read-back, cleanup errors, legacy PAL and 1..100 progress.");
    return 0;
}
