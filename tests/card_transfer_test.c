/* Exercise the ACTUAL transfer implementation against isolated simulated cards.
   No real card, USB drive, or MagicGate hardware is accessed by these tests. */
#define TRANSFER_HOST_TEST
#include "../installer/card_transfer.c"
static char testroot[512],cardroot[2][640],usbroot[640],message[512],summary[512];
static int async_result,answers[8],answer_count,answer_at,formats[2],present[2],megabytes[2],locked;
static int bind_calls,bind_fail,short_write,corrupt_read,attr_fail,usb_type,usb_present,source_port;
static int max_progress,write_count,ordinary_written,first_loader,attribute_count,source_changed;
static int safe_notices,usb_close_fail,usb_corrupt_read,usb_scan_fail,usb_scan_close_fail,usb_mkdir_fail;
static unsigned long long usb_free;
static DIR *mc_dirs[2],*usb_dirs[32];
static char mc_dirpath[2][800],usb_dirpath[32][800],fdpath[256][800];
static int fd_card[256],fd_writing[256],fd_open[256];
static unsigned char loader[78736],helper[128];
int InstallLockSema=1;
static int result(int value){async_result=value;return 0;}
static void nativepath(char *out,int port,const char *path){assert(port>=0 && port<2 && path[0]=='/' && !strstr(path,".."));snprintf(out,800,"%s%s",cardroot[port],path);}
static void usbpath(char *out,const char *path){assert(!strncmp(path,"mass0:",6) && !strstr(path,".."));snprintf(out,800,"%s%s",usbroot,path+6);}
static int posixstat(const char *path,iox_stat_t *v){struct stat st;if(stat(path,&st))return -errno;v->mode=st.st_mode;v->size=st.st_size;v->hisize=0;return 0;}
static void erase(const char *path){struct stat st;DIR *d;struct dirent *e;char child[1000];assert(!strncmp(path,testroot,strlen(testroot)));assert(!stat(path,&st));if(!S_ISDIR(st.st_mode)){assert(!unlink(path));return;}d=opendir(path);assert(d);while((e=readdir(d)))if(strcmp(e->d_name,".") && strcmp(e->d_name,"..")){snprintf(child,sizeof(child),"%s/%s",path,e->d_name);erase(child);}closedir(d);assert(!rmdir(path));}
static void fixture(const char *root,const char *rel,const char *bytes,int directory){char path[800];snprintf(path,sizeof(path),"%s/%s",root,rel);if(directory){assert(!mkdir(path,0700));return;}FILE *f=fopen(path,"wb");assert(f);assert(fwrite(bytes,1,strlen(bytes),f)==strlen(bytes));assert(!fclose(f));}
static int exists(const char *root,const char *rel){char path[800];snprintf(path,sizeof(path),"%s/%s",root,rel);return access(path,F_OK)==0;}
static void content(const char *root,const char *rel,const char *expected){char path[800],data[100];snprintf(path,sizeof(path),"%s/%s",root,rel);FILE*f=fopen(path,"rb");assert(f);int n=fread(data,1,sizeof(data),f);assert(n==(int)strlen(expected) && !memcmp(data,expected,n));fclose(f);}
static void setup(const char *name,int fmcb){safe_notices=usb_close_fail=usb_corrupt_read=usb_scan_fail=usb_scan_close_fail=usb_mkdir_fail=0;summary[0]=0;memset(fd_open,0,sizeof(fd_open));char parent[640];snprintf(parent,sizeof(parent),"%s/%s",testroot,name);assert(!mkdir(parent,0700));for(int i=0;i<2;i++){snprintf(cardroot[i],sizeof(cardroot[i]),"%s/card%d",parent,i);assert(!mkdir(cardroot[i],0700));present[i]=1;megabytes[i]=8;formats[i]=0;mc_dirs[i]=NULL;}snprintf(usbroot,sizeof(usbroot),"%s/usb",parent);assert(!mkdir(usbroot,0700));fixture(usbroot,"outside.txt","DO NOT TOUCH",0);fixture(cardroot[0],"MySave",NULL,1);fixture(cardroot[0],"MySave/Game.Dat","Custom save bytes",0);fixture(cardroot[0],"Empty",NULL,1);fixture(cardroot[0],"Zero.bin","",0);fixture(cardroot[1],"OldSave","old destination",0);if(fmcb){fixture(cardroot[0],"BEEXEC-SYSTEM",NULL,1);fixture(cardroot[0],"BEEXEC-SYSTEM/osdmain.elf","OLD SOURCE BINDING",0);fixture(cardroot[0],"SYS-CONF",NULL,1);fixture(cardroot[0],"SYS-CONF/endvdpl.irx","OLD HELPER BINDING",0);fixture(cardroot[0],"SYS-CONF/FREEMCB.CNF","Custom config names",0);fixture(cardroot[0],"MySave/Edited.ELF","Edited application",0);}answer_count=answer_at=bind_calls=bind_fail=short_write=corrupt_read=attr_fail=locked=max_progress=write_count=ordinary_written=first_loader=attribute_count=source_changed=0;source_port=0;usb_type=4;usb_present=1;usb_free=1ull<<34;message[0]=0;memset(fd_card,-1,sizeof(fd_card));memset(usb_dirs,0,sizeof(usb_dirs));}
static void respond(int a,int b,int c){answer_at=0;answers[0]=a;answers[1]=b;answers[2]=c;answer_count=3;}
int ShowMessageBox(int a,int b,int c,int d,const char *text,int title){
    snprintf(message,sizeof(message),"%s",text);
    if(strstr(text,"Operation complete"))snprintf(summary,sizeof(summary),"%s",text);
    if(strstr(text,"You can now remove the USB stick")){
        assert(!locked && !CopyBuffer && !ReadbackBuffer && max_progress==100);
        assert(strstr(summary,"PASSED"));
        for(int i=0;i<256;i++)assert(!fd_open[i]);
        for(int i=0;i<32;i++)assert(!usb_dirs[i]);
        safe_notices++;
    }
    if(a<0 || (a==SYS_UI_LBL_OK && !strstr(text,"Select USB backup")))return 0;
    assert(answer_at<answer_count);
    if(strstr(text,"FORMATTED") && source_changed){fixture(cardroot[source_port],"MySave/Game.Dat","CHANGED",0);}
    return answers[answer_at++];
}
void WaitSema(int n){assert(!locked);locked=1;}
void SignalSema(int n){assert(locked);locked=0;}
void InitProgressScreen(int label){max_progress=0;}
void DrawFileCopyProgressScreen(float f){int n=f*100;assert(n>=max_progress && n<=100);max_progress=n;}
int MCToolsGetMCInfo(int p,int s,struct MCTools_McSpecData *v){assert(s==0);if(!present[p])return -1;v->PageSize=512;v->CardSize=megabytes[p]*2048;return 0;}
int mcGetInfo(int p,int s,int *type,int *free_kb,int *formatted){assert(s==0);*type=present[p]?MC_TYPE_PS2:0;*formatted=1;*free_kb=megabytes[p]*1024-300;return result(present[p]?0:-3);}
int mcSync(int mode,int *cmd,int *value){*value=async_result;return 1;}
static int opened(const char *path,int flags,int card){int fd=open(path,flags,0600);if(fd<0)return -errno;assert(fd<256);fd_open[fd]=1;snprintf(fdpath[fd],sizeof(fdpath[fd]),"%s",path);fd_card[fd]=card;fd_writing[fd]=(flags&O_ACCMODE)!=O_RDONLY;if(fd_writing[fd] && card>=0){assert(card!=source_port);if(strstr(path,"osdmain.elf") || strstr(path,"endvdpl.irx")){assert(!ordinary_written);first_loader++;}else ordinary_written=1;}return fd;}
int mcOpen(int p,int s,const char *name,int flags){char path[800];nativepath(path,p,name);return result(opened(path,flags,p));}
int mcRead(int fd,void *buf,int n){int r=read(fd,buf,n);if(corrupt_read && r>0 && fd_card[fd]!=source_port && strstr(fdpath[fd],"Game.Dat"))((char*)buf)[0]^=1;return result(r<0?-errno:r);}
int mcWrite(int fd,void *buf,int n){assert(fd_card[fd]!=source_port);write_count++;if(short_write)return result(0);int r=write(fd,buf,n);return result(r<0?-errno:r);}
int mcClose(int fd){fd_open[fd]=0;return result(close(fd)<0?-errno:0);}
int mcMkDir(int p,int s,const char *name){char path[800];assert(p!=source_port);nativepath(path,p,name);return result(mkdir(path,0700)<0?-errno:0);}
int mcFormat(int p,int s){assert(p!=source_port);formats[p]++;erase(cardroot[p]);assert(!mkdir(cardroot[p],0700));return result(0);}
static void meta(const char *path,const char *name,sceMcTblGetDir *v){struct stat st;assert(!stat(path,&st));memset(v,0,sizeof(*v));v->AttrFile=0x8407|(S_ISDIR(st.st_mode)?32:16|128);v->FileSizeByte=st.st_size;memset(v->CreateDateTime,0x14,8);memset(v->ModifyDateTime,0x25,8);snprintf(v->EntryName,32,"%s",name);}
int mcGetDir(int p,int s,const char *pattern,unsigned mode,int max,sceMcTblGetDir *v){char path[800],rel[320];struct dirent *e;int n=0;assert(max==16 && s==0);snprintf(rel,sizeof(rel),"%s",pattern);assert(rel[strlen(rel)-1]=='*');rel[strlen(rel)-1]=0;nativepath(path,p,rel);if(!mode){if(mc_dirs[p])closedir(mc_dirs[p]);mc_dirs[p]=opendir(path);snprintf(mc_dirpath[p],sizeof(mc_dirpath[p]),"%s",path);}if(!mc_dirs[p])return result(-4);while(n<max && (e=readdir(mc_dirs[p]))){char child[1000];snprintf(child,sizeof(child),"%s/%s",mc_dirpath[p],e->d_name);meta(child,e->d_name,&v[n++]);}if(n==0){closedir(mc_dirs[p]);mc_dirs[p]=NULL;}return result(n);}
int mcSetFileInfo(int p,int s,const char *name,sceMcTblGetDir *v,int flags){assert(p!=source_port);attribute_count++;if(flags&sceMcFileInfoCreate)assert(v->CreateDateTime[0]==0x14 && v->ModifyDateTime[0]==0x25);if(attr_fail)return result(-5);return result(0);}
int fileXioOpen(const char *name,int flags,int mode){char path[800];usbpath(path,name);return opened(path,flags,-1);}
int fileXioRead(int fd,void *b,int n){int r=read(fd,b,n);if(usb_corrupt_read && r>0 && strstr(fdpath[fd],"Game.Dat"))((char*)b)[0]^=1;return r<0?-errno:r;}
int fileXioWrite(int fd,void *b,int n){assert(strstr(fdpath[fd],"/Back Up"));if(short_write)return 0;int r=write(fd,b,n);return r<0?-errno:r;}
int fileXioClose(int fd){int writing=fd_writing[fd];if(writing)assert(!fsync(fd));fd_open[fd]=0;int r=close(fd);return usb_close_fail && writing?-EIO:r<0?-errno:0;}
int fileXioGetStat(const char *name,iox_stat_t *v){char path[800];if(!usb_present || strncmp(name,"mass0:",6))return -ENODEV;usbpath(path,name);return posixstat(path,v);}
int fileXioDopen(const char *name){char path[800];usbpath(path,name);for(int i=0;i<32;i++)if(!usb_dirs[i]){usb_dirs[i]=opendir(path);if(!usb_dirs[i])return -errno;snprintf(usb_dirpath[i],800,"%s",path);return i;}return -EMFILE;}
int fileXioDread(int fd,iox_dirent_t *v){if(usb_scan_fail)return -EIO;struct dirent *e=readdir(usb_dirs[fd]);char path[1000];if(!e)return 0;snprintf(v->name,sizeof(v->name),"%s",e->d_name);snprintf(path,sizeof(path),"%s/%s",usb_dirpath[fd],e->d_name);assert(!posixstat(path,&v->stat));return 1;}
int fileXioDclose(int fd){int r=closedir(usb_dirs[fd]);usb_dirs[fd]=NULL;return usb_scan_close_fail?-EIO:r<0?-errno:0;}
int fileXioDevctl(const char *name,int cmd,void *arg,unsigned al,void *out,unsigned len){assert(!strcmp(name,"mass0:/") && cmd==CT_SPACE_CMD && len==32);unsigned *d=out;d[0]=1;d[1]=usb_type;d[2]=32768;d[4]=usb_free;d[5]=usb_free>>32;return 0;}
int fileXioMkdir(const char *name,int mode){char path[800];usbpath(path,name);assert(strstr(path,"/Back Up"));if(usb_mkdir_fail)return -EEXIST;return mkdir(path,0700)<0?-errno:0;}
int fileXioRemove(const char *name){assert(!"USB deletion is forbidden");return -EPERM;}
int fileXioRmdir(const char *name){assert(!"USB deletion is forbidden");return -EPERM;}
int TransferTargetSupported(unsigned char p,unsigned char s){return present[p]?0:-1;}
int PrepareTransferInstallation(unsigned char p,unsigned char s){bind_calls++;if(bind_fail)return -5;memset(loader,0x71,sizeof(loader));memset(helper,0x72,sizeof(helper));loader[40]=helper[40]=p;return 0;}
void ReleaseBackupInstallation(void){}
const unsigned char *PreparedTransferLoader(int h,unsigned int *n){*n=h?128:78736;return h?helper:loader;}
const char *GetRequiredBackupBootName(void){return "osdmain.elf";}
static void complete(void){assert(strstr(summary,"Operation complete") && strstr(summary,"PASSED") && max_progress==100 && !locked);}
static void unchanged(void){content(cardroot[source_port],"MySave/Game.Dat","Custom save bytes");content(usbroot,"outside.txt","DO NOT TOUCH");}
static void fail_before_format(void){assert(!formats[0] && !formats[1] && max_progress<100 && !locked);content(cardroot[1],"OldSave","old destination");}
int main(int argc,char **argv){assert(argc==2);snprintf(testroot,sizeof(testroot),"%s/run-XXXXXX",argv[1]);assert(mkdtemp(testroot));assert(sizeof(sceMcTblGetDir)==64);
setup("fmcb-8-to-16",1);megabytes[1]=16;respond(1,1,1);RunCardDuplicator();complete();assert(formats[1]==1 && first_loader==2 && bind_calls==2);unchanged();content(cardroot[1],"MySave/Edited.ELF","Edited application");assert(exists(cardroot[1],"Empty") && exists(cardroot[1],"Zero.bin") && !exists(cardroot[1],"OldSave"));
setup("saves-only",0);respond(2,1,1);RunCardDuplicator();complete();assert(!bind_calls && !first_loader && !exists(cardroot[1],"BEEXEC-SYSTEM") && !exists(cardroot[1],"SYS-CONF"));unchanged();
setup("larger-to-smaller-fitting",1);megabytes[0]=16;respond(1,1,1);RunCardDuplicator();complete();unchanged();
setup("reverse",0);char swap[640];strcpy(swap,cardroot[0]);strcpy(cardroot[0],cardroot[1]);strcpy(cardroot[1],swap);source_port=1;respond(2,2,1);RunCardDuplicator();complete();assert(formats[0]==1 && !formats[1]);unchanged();
setup("cancel-warning",1);respond(1,1,2);RunCardDuplicator();fail_before_format();unchanged();
setup("cancel-mode",1);respond(0,0,0);RunCardDuplicator();fail_before_format();
setup("missing-destination",1);present[1]=0;respond(1,1,1);RunCardDuplicator();fail_before_format();
setup("binding-fails",1);bind_fail=1;respond(1,1,1);RunCardDuplicator();fail_before_format();
setup("fmcb-layout-missing",0);respond(1,1,1);RunCardDuplicator();fail_before_format();assert(strstr(message,"PAL Free McBoot"));
setup("source-changes",0);source_changed=1;respond(2,1,1);RunCardDuplicator();fail_before_format();assert(strstr(message,"has not been modified"));
setup("no-fit",0);char big[800];snprintf(big,sizeof(big),"%s/Huge.bin",cardroot[0]);int fd=open(big,O_WRONLY|O_CREAT,0600);assert(fd>=0 && !ftruncate(fd,9*1024*1024));close(fd);respond(2,1,1);RunCardDuplicator();fail_before_format();
setup("short-write",0);short_write=1;respond(2,1,1);RunCardDuplicator();assert(strstr(message,"Operation failed") && max_progress<100 && formats[1]==1);unchanged();
setup("readback-corruption",0);corrupt_read=1;respond(2,1,1);RunCardDuplicator();assert(strstr(message,"Read-back and compare") && max_progress<100);unchanged();
setup("attribute-failure",0);attr_fail=1;respond(2,1,1);RunCardDuplicator();assert(strstr(message,"attributes") && max_progress<100);unchanged();
setup("backup-and-restore",1);respond(1,1,0);RunCardUSBBackup();complete();unchanged();assert(exists(usbroot,"Back Up/MySave/Game.Dat") && !exists(usbroot,"Back Up/.UFMCB-BACKUP-INFO"));content(usbroot,"Back Up/BEEXEC-SYSTEM/osdmain.elf","OLD SOURCE BINDING");max_progress=0;answer_at=0;respond(1,2,1);RunUSBCardRestore();complete();assert(formats[1]==1 && bind_calls==2 && first_loader==2);unchanged();content(cardroot[1],"SYS-CONF/FREEMCB.CNF","Custom config names");assert(!exists(cardroot[1],".UFMCB-BACKUP-INFO"));
setup("preserve-backup",0);fixture(usbroot,"Back Up",NULL,1);fixture(usbroot,"Back Up/OLD",NULL,1);fixture(usbroot,"Back Up/OLD/old.txt","old",0);respond(1,1,0);RunCardUSBBackup();complete();assert(exists(usbroot,"Back Up/OLD/old.txt") && exists(usbroot,"Back Up 1/MySave/Game.Dat"));unchanged();
setup("cancel-backup",0);fixture(usbroot,"Back Up",NULL,1);fixture(usbroot,"Back Up/old.txt","old",0);respond(1,2,0);RunCardUSBBackup();content(usbroot,"Back Up/old.txt","old");unchanged();
setup("unsupported-usb-format",0);usb_type=2;respond(1,1,0);RunCardUSBBackup();assert(strstr(message,"USB must be FAT32 or exFAT") && !exists(usbroot,"Back Up"));unchanged();
setup("usb-no-space",0);usb_free=1024;respond(1,1,0);RunCardUSBBackup();assert(strstr(message,"Not enough USB space") && !exists(usbroot,"Back Up"));unchanged();
setup("case-collision",0);fixture(cardroot[0],"MySave/game.dat","distinct lowercase",0);respond(1,1,0);RunCardUSBBackup();assert(strstr(message,"Operation failed") && !exists(usbroot,"Back Up"));unchanged();
setup("unsupported-usb-name",0);fixture(cardroot[0],"MySave/a:b","unsupported",0);respond(1,1,0);RunCardUSBBackup();assert(strstr(message,"Operation failed") && !exists(usbroot,"Back Up"));unchanged();
setup("missing-restore",0);respond(1,2,1);RunUSBCardRestore();fail_before_format();
setup("many-entries",0);for(int i=0;i<70;i++){char rel[80];snprintf(rel,sizeof(rel),"MySave/file%02d.dat",i);fixture(cardroot[0],rel,"numbered",0);}respond(2,1,1);RunCardDuplicator();complete();assert(exists(cardroot[1],"MySave/file69.dat"));unchanged();
setup("card-info",1);char info[180];GetCardInformation(0,info,sizeof(info));assert(strstr(info,"8 MB") && strstr(info,"Free") && strstr(info,"loader found") && strstr(info,"Config found"));present[1]=0;GetCardInformation(1,info,sizeof(info));assert(strstr(info,"No recognised"));
setup("128MB-duplicate",1);megabytes[0]=megabytes[1]=128;respond(1,1,1);RunCardDuplicator();complete();unchanged();assert(formats[1]==1 && first_loader==2);
setup("128-to-8-fitting",1);megabytes[0]=128;respond(1,1,1);RunCardDuplicator();complete();unchanged();
setup("fat32-backup-restore",1);megabytes[0]=128;megabytes[1]=16;usb_type=3;respond(1,1,0);RunCardUSBBackup();complete();unchanged();content(usbroot,"Back Up/BEEXEC-SYSTEM/osdmain.elf","OLD SOURCE BINDING");answer_at=0;respond(1,2,1);RunUSBCardRestore();complete();assert(formats[1]==1 && bind_calls==2 && first_loader==2);unchanged();
setup("fat32-backup-no-space",0);usb_type=3;usb_free=1024;respond(1,1,0);RunCardUSBBackup();assert(strstr(message,"Not enough USB space") && !exists(usbroot,"Back Up"));unchanged();
setup("fat32-replace-warning",0);usb_type=3;fixture(usbroot,"Back Up",NULL,1);fixture(usbroot,"Back Up/old.txt","old",0);respond(1,2,0);RunCardUSBBackup();content(usbroot,"Back Up/old.txt","old");unchanged();
setup("fat32-case-collision",0);usb_type=3;fixture(cardroot[0],"MySave/game.dat","distinct lowercase",0);respond(1,1,0);RunCardUSBBackup();assert(strstr(message,"Operation failed") && !exists(usbroot,"Back Up"));unchanged();
setup("unsupported-restore-format",1);respond(1,1,0);RunCardUSBBackup();complete();usb_type=2;answer_at=0;max_progress=0;respond(1,2,1);RunUSBCardRestore();fail_before_format();unchanged();assert(strstr(message,"FAT32 or exFAT"));

setup("sequential-three-backups",1);for(int i=0;i<3;i++){respond(1,1,0);RunCardUSBBackup();complete();}assert(safe_notices==3);content(usbroot,"Back Up/MySave/Game.Dat","Custom save bytes");content(usbroot,"Back Up 1/MySave/Game.Dat","Custom save bytes");content(usbroot,"Back Up 2/MySave/Game.Dat","Custom save bytes");unchanged();
setup("highest-number-not-gap",0);fixture(usbroot,"Back Up 7",NULL,1);fixture(usbroot,"Back Up 7/original","KEEP",0);respond(1,1,0);RunCardUSBBackup();complete();assert(exists(usbroot,"Back Up 8/MySave/Game.Dat") && !exists(usbroot,"Back Up"));content(usbroot,"Back Up 7/original","KEEP");unchanged();
setup("file-name-reserves-number",0);fixture(usbroot,"Back Up","KEEP FILE",0);respond(1,1,0);RunCardUSBBackup();complete();content(usbroot,"Back Up","KEEP FILE");assert(exists(usbroot,"Back Up 1/MySave/Game.Dat"));unchanged();
setup("legacy-lowercase-restore",1);respond(1,1,0);RunCardUSBBackup();complete();char upper[800],lower[800];snprintf(upper,sizeof(upper),"%s/Back Up",usbroot);snprintf(lower,sizeof(lower),"%s/back up",usbroot);assert(!rename(upper,lower));respond(1,1,0);RunCardUSBBackup();complete();assert(exists(usbroot,"Back Up 1/MySave/Game.Dat"));respond(1,2,1);RunUSBCardRestore();complete();assert(formats[1]==1 && safe_notices==3);unchanged();
setup("choose-second-backup",1);respond(1,1,0);RunCardUSBBackup();complete();fixture(cardroot[0],"MySave/Edited.ELF","SECOND BACKUP APP",0);respond(1,1,0);RunCardUSBBackup();complete();respond(2,1,2);answers[3]=1;answer_count=4;RunUSBCardRestore();complete();content(cardroot[1],"MySave/Edited.ELF","SECOND BACKUP APP");content(usbroot,"Back Up/MySave/Edited.ELF","Edited application");assert(safe_notices==3);unchanged();
setup("cancel-restore-selection",1);respond(1,1,0);RunCardUSBBackup();complete();respond(4,0,0);RunUSBCardRestore();assert(!formats[1] && safe_notices==1);content(cardroot[1],"OldSave","old destination");unchanged();
setup("usb-close-flush-failure",0);usb_close_fail=1;respond(1,1,0);RunCardUSBBackup();assert(strstr(message,"Operation failed") && max_progress<100 && !safe_notices && !locked);unchanged();
setup("usb-readback-corruption",0);usb_corrupt_read=1;respond(1,1,0);RunCardUSBBackup();assert(strstr(message,"Operation failed") && max_progress<100 && !safe_notices);unchanged();
setup("usb-write-failure",0);short_write=1;respond(1,1,0);RunCardUSBBackup();assert(strstr(message,"Operation failed") && !safe_notices);unchanged();
setup("root-scan-failure",0);usb_scan_fail=1;respond(1,1,0);RunCardUSBBackup();assert(strstr(message,"Operation failed") && !exists(usbroot,"Back Up") && !safe_notices);unchanged();
setup("root-close-failure",0);usb_scan_close_fail=1;respond(1,1,0);RunCardUSBBackup();assert(strstr(message,"Operation failed") && !exists(usbroot,"Back Up") && !safe_notices);unchanged();
setup("create-collision-no-delete",0);usb_mkdir_fail=1;respond(1,1,0);RunCardUSBBackup();assert(strstr(message,"has not been modified") && !safe_notices && !exists(usbroot,"Back Up"));unchanged();
setup("number-overflow",0);fixture(usbroot,"Back Up 4294967295",NULL,1);respond(1,1,0);RunCardUSBBackup();assert(strstr(message,"Operation failed") && !exists(usbroot,"Back Up") && !safe_notices);unchanged();
setup("number-parser",0);unsigned number;assert(BackupNumber("Back Up",&number)==1 && number==0);assert(BackupNumber("back up 10",&number)==1 && number==10);assert(!BackupNumber("Back Up 01",&number) && !BackupNumber("Back Up 0",&number) && !BackupNumber("Back Up notes",&number));assert(BackupNumber("Back Up 4294967296",&number)<0);
setup("browse-back-wrap",1);respond(1,1,0);RunCardUSBBackup();fixture(cardroot[0],"MySave/Edited.ELF","LATEST APP",0);respond(1,1,0);RunCardUSBBackup();respond(3,1,2);answers[3]=1;answer_count=4;RunUSBCardRestore();complete();content(cardroot[1],"MySave/Edited.ELF","LATEST APP");unchanged();
setup("cancel-backup-no-removal-notice",0);respond(1,2,0);RunCardUSBBackup();assert(!safe_notices && !exists(usbroot,"Back Up"));unchanged();

setup("restore-write-failure-no-notice",1);respond(1,1,0);RunCardUSBBackup();complete();short_write=1;respond(1,2,1);RunUSBCardRestore();assert(strstr(message,"Operation failed") && safe_notices==1 && max_progress<100 && formats[1]==1);unchanged();
setup("restore-cancel-format-no-notice",1);respond(1,1,0);RunCardUSBBackup();complete();respond(1,2,2);RunUSBCardRestore();assert(!formats[1] && safe_notices==1);content(cardroot[1],"OldSave","old destination");unchanged();
setup("restore-too-large-no-format",1);megabytes[0]=16;char huge[800];snprintf(huge,sizeof(huge),"%s/Large.bin",cardroot[0]);int hugefd=open(huge,O_CREAT|O_WRONLY,0600);assert(hugefd>=0 && !ftruncate(hugefd,9*1024*1024));close(hugefd);respond(1,1,0);RunCardUSBBackup();complete();max_progress=0;respond(1,2,1);RunUSBCardRestore();fail_before_format();assert(safe_notices==1 && strstr(message,"will not fit"));unchanged();
puts("PASS: 50 actual-transfer simulations (FMCB/saves-only, both directions, 128MB/larger cards, FAT32/exFAT backup/restore, capacity, warnings, failures, attributes, no metadata file, numbered folders, selection, safe removal after close/verification, source/USB scope and continuation).");return 0;}
