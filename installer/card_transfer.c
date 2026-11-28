/* File-level transfers: no raw card writes and NEVER a USB format operation. */
#ifdef TRANSFER_HOST_TEST
#include "../tests/transfer_mock.h"
#else
#include <kernel.h>
#include <libmc.h>
#include <fileXio_rpc.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/fcntl.h>
#include <zlib.h>
#include "main.h"
#include "system.h"
#include "mctools_rpc.h"
#include "UI.h"
#include "menu.h"
#include "backup_install.h"
#endif
#include "card_transfer.h"

#define CT_PATH 240
#define CT_LIMIT 4096
#define CT_CHUNK 32768
#define CT_SPACE_CMD 0x55464D01
typedef struct { int usb, port; char root[64]; } Endpoint;
typedef struct {
    char path[CT_PATH];
    unsigned int size, crc, directory, loader;
    unsigned char metadata[64];
    unsigned int has_metadata;
} Entry;
typedef struct { Entry *entry; unsigned int count, allocated; } Tree;
typedef struct { unsigned int number; char name[32]; } USBBackup;
typedef struct {
    USBBackup *entry;
    unsigned int count, highest;
    int any;
} USBBackups;
static const char *TransferStage;
static char TransferPath[256];
static unsigned char *CopyBuffer, *ReadbackBuffer;
static int DestinationChanged;
extern int InstallLockSema;

static void Stage(const char *stage, const char *path)
{
    TransferStage = stage;
    snprintf(TransferPath, sizeof(TransferPath), "%s", path ? path : "");
}
static void Failure(int error)
{
    char text[480];
    snprintf(text, sizeof(text), "Operation failed.\nStep: %s\nFile/folder: %s\nError: %d\n%s\nPlease photograph this message.",
             TransferStage ? TransferStage : "Preparation", TransferPath, error,
             DestinationChanged ? "Destination may be incomplete. Do not use it as a finished copy." : "Destination has not been modified.");
    ShowMessageBox(SYS_UI_LBL_OK, -1, -1, -1, text, SYS_UI_LBL_ERROR);
}
static int Sync(int request)
{
    int value, status;
    if (request < 0) return request;
    status = mcSync(0, NULL, &value);
    return status < 0 ? status : value;
}
static int Path(const Endpoint *ep, const char *relative, char out[320])
{
    int n = snprintf(out, 320, "%s/%s", ep->usb ? ep->root : "", relative);
    return n < 0 || n >= 320 ? -ENAMETOOLONG : 0;
}
static int Open(const Endpoint *ep, const char *relative, int writing)
{
    char path[320]; int flags = writing ? O_WRONLY | O_CREAT | O_TRUNC : O_RDONLY;
    if (Path(ep, relative, path) < 0) return -ENAMETOOLONG;
    return ep->usb ? fileXioOpen(path, flags, 0666) : Sync(mcOpen(ep->port, 0, path, flags));
}
static int Read(const Endpoint *ep, int fd, void *data, unsigned int length)
{ return ep->usb ? fileXioRead(fd, data, length) : Sync(mcRead(fd, data, length)); }
static int Write(const Endpoint *ep, int fd, void *data, unsigned int length)
{ return ep->usb ? fileXioWrite(fd, data, length) : Sync(mcWrite(fd, data, length)); }
static int Close(const Endpoint *ep, int fd)
{ return ep->usb ? fileXioClose(fd) : Sync(mcClose(fd)); }
static int CardStatus(int port, int need_formatted, int unchanged,
                      unsigned long long *capacity, unsigned long long *available)
{
    struct MCTools_McSpecData spec;
    int type=-1, formatted=-1, free_kb=-1, r;
    if (port < 0 || port > 1) return -EINVAL;
    r=Sync(mcGetInfo(port,0,&type,&free_kb,&formatted));
    if (r < -2 || (unchanged && r != 0) || type != MC_TYPE_PS2 || (need_formatted && !formatted)) return -ENODEV;
    if (MCToolsGetMCInfo(port,0,&spec)<0 || spec.CardSize <= 0 || spec.PageSize != 512) return -ENODEV;
    *capacity=(unsigned long long)(unsigned int)spec.CardSize*spec.PageSize;
    if (*capacity < 8u*1024u*1024u || *capacity > 2ull*1024*1024*1024) return -ENOTSUP;
    *available=free_kb < 0 ? 0 : (unsigned long long)free_kb*1024;
    if(*available>*capacity)return -EIO;
    return 0;
}
static int Component(const char *name, int usb)
{
    unsigned int i, n=strlen(name);
    if (!n || n > 31 || !strcmp(name,".") || !strcmp(name,"..")) return -EINVAL;
    for(i=0;i<n;i++) {
        unsigned char c=name[i];
        if (c=='/' || c=='\\' || c < 32) return -EINVAL;
        /* Do not silently change a PS2 name FAT32/exFAT cannot represent exactly. */
        if (usb && (c>=127 || strchr("\"*:<>?|",c))) return -ENOTSUP;
    }
    if (usb && (name[n-1]=='.' || name[n-1]==' ')) return -ENOTSUP;
    return 0;
}
static int ASCIIEqual(const char *a,const char *b)
{
    while(*a && *b) {
        unsigned char x=*a++, y=*b++;
        if(x>='a' && x<='z') x-=32;
        if(y>='a' && y<='z') y-=32;
        if(x!=y) return 0;
    }
    return *a==*b;
}
static int Add(Tree *tree, const char *parent, const char *name, unsigned int size, int directory,
                const sceMcTblGetDir *meta, int usb)
{
    Entry e; unsigned int i; int n;
    if(Component(name,usb)<0) return -ENOTSUP;
    memset(&e,0,sizeof(e));
    n=snprintf(e.path,sizeof(e.path),"%s%s%s",parent,*parent?"/":"",name);
    if(n<0 || n>=sizeof(e.path)) return -ENAMETOOLONG;
    for(i=0;i<tree->count;i++) if(!strcmp(tree->entry[i].path,e.path) || (usb && ASCIIEqual(tree->entry[i].path,e.path))) return -EEXIST;
    if(tree->count>=CT_LIMIT) return -E2BIG;
    if(tree->count==tree->allocated) {
        unsigned int more=tree->allocated ? tree->allocated*2 : 64;
        Entry *p=realloc(tree->entry,more*sizeof(Entry));
        if(!p) return -ENOMEM;
        tree->entry=p; tree->allocated=more;
    }
    e.directory=directory; e.size=directory?0:size;
    if(meta) { memcpy(e.metadata,meta,64); e.has_metadata=1; }
    tree->entry[tree->count++]=e;
    return 0;
}
static int ScanDirectory(const Endpoint *source, Tree *tree, const char *relative, int usb_rules, int include_metadata)
{
    char path[320]; int r, i, first=1;
    Stage("Scan source folders",relative);
    if(source->usb) {
        int fd; iox_dirent_t dir;
        if(Path(source,relative,path)<0) return -ENAMETOOLONG;
        fd=fileXioDopen(path); if(fd<0) return fd;
        while((r=fileXioDread(fd,&dir))>0) {
            if(!memchr(dir.name,0,sizeof(dir.name))) {r=-EINVAL;break;}
            if(!strcmp(dir.name,".") || !strcmp(dir.name,"..")) continue;
            if(!FIO_S_ISDIR(dir.stat.mode) && !FIO_S_ISREG(dir.stat.mode)) {r=-ENOTSUP;break;}
            if(dir.stat.hisize) {r=-EFBIG;break;}
            r=Add(tree,relative,dir.name,dir.stat.size,FIO_S_ISDIR(dir.stat.mode),NULL,usb_rules);
            if(r<0) break;
        }
        i=fileXioDclose(fd); return r<0 ? r : i;
    } else {
        sceMcTblGetDir table[16] __attribute__((aligned(64)));
        i=snprintf(path,sizeof(path),"/%s%s*",relative,*relative?"/":"");
        if(i<0 || i>=sizeof(path)) return -ENAMETOOLONG;
        do {
            memset(table,0,sizeof(table));
            r=Sync(mcGetDir(source->port,0,path,first?0:1,16,table));first=0;
            if(r<0) return r;
            if(r>16) return -EIO;
            for(i=0;i<r;i++) {
                char *name=(char*)table[i].EntryName; int result;
                if(!memchr(name,0,32)) return -EINVAL;
                if(!strcmp(name,".") || !strcmp(name,"..")) continue;
                if(!(table[i].AttrFile & (sceMcFileAttrSubdir|sceMcFileAttrFile))) return -EIO;
                result=Add(tree,relative,name,table[i].FileSizeByte,(table[i].AttrFile & sceMcFileAttrSubdir)!=0,&table[i],usb_rules);
                if(result<0) return result;
            }
        } while(r>0);
    }
    return 0;
}
static int Scan(const Endpoint *source, Tree *tree, int usb_rules, int include_metadata)
{
    unsigned int i; int r;
    r=ScanDirectory(source,tree,"",usb_rules,include_metadata); if(r<0) return r;
    /* Finish each mcGetDir continuation BEFORE traversing children. */
    for(i=0;i<tree->count;i++) if(tree->entry[i].directory) {
        char dir[CT_PATH]; strcpy(dir,tree->entry[i].path);
        r=ScanDirectory(source,tree,dir,usb_rules,include_metadata); if(r<0)return r;
    }
    return 0;
}
static int Checksum(const Endpoint *source, Entry *entry, unsigned int *checksum)
{
    unsigned int offset=0,crc=crc32(0L,Z_NULL,0); int fd, r=0, closed;
    Stage("Check source file",entry->path);
    fd=Open(source,entry->path,0);if(fd<0)return fd;
    while(offset<entry->size) {
        unsigned int amount=entry->size-offset;if(amount>CT_CHUNK)amount=CT_CHUNK;
        r=Read(source,fd,CopyBuffer,amount);
        if(r!=(int)amount){r=r<0?r:-EIO;goto done;}
        crc=crc32(crc,CopyBuffer,amount);offset+=amount;
    }
    r=Read(source,fd,CopyBuffer,1);if(r!=0){r=r<0?r:-EIO;goto done;}
    *checksum=crc;
done:
    closed=Close(source,fd);return r<0?r:closed;
}
static int CheckTree(const Endpoint *source, Tree *tree, int compare)
{
    unsigned int i,crc;int r;
    for(i=0;i<tree->count;i++)if(!tree->entry[i].directory) {
        r=Checksum(source,&tree->entry[i],&crc);if(r<0)return r;
        if(compare && crc!=tree->entry[i].crc)return -EIO;
        tree->entry[i].crc=crc;
    }
    return 0;
}
static int MainLoader(const char *path)
{
    const char *name;
    if(strlen(path)<15 || path[0]!='B' || strncmp(path+2,"EXEC-SYSTEM/",12))return 0;
    name=path+14;
    if(!strcmp(name,"osdmain.elf") || !strcmp(name,"xosdmain.elf"))return 1;
    return strlen(name)==10 && !strncmp(name,"osd",3) && name[3]>='0' && name[3]<='9' && name[4]>='0' && name[4]<='9' && name[5]>='0' && name[5]<='9' && !strcmp(name+6,".elf");
}
static int BootTree(Tree *tree)
{
    unsigned int i;int pal=0,main=0,helper=0,sys=0,exec=0,r;
    const char *legacy=GetRequiredBackupBootName();
    for(i=0;i<tree->count;i++) {
        Entry *e=&tree->entry[i];
        if(e->directory){if(!strcmp(e->path,"SYS-CONF"))sys=1;if(!strcmp(e->path,"BEEXEC-SYSTEM"))exec=1;continue;}
        if(MainLoader(e->path)) {
            e->loader=1;e->size=78736;
            if(!strncmp(e->path,"BEEXEC-SYSTEM/",14))pal=1;
            if(!strcmp(e->path,"BEEXEC-SYSTEM/osdmain.elf"))main=1;
        }
        if(!strcmp(e->path,"SYS-CONF/endvdpl.irx")){e->loader=2;e->size=128;helper=1;}
    }
    if(!pal || !exec)return -ENOTSUP; /* Never erase for an unrecognised boot layout. */
    if(!sys){r=Add(tree,"","SYS-CONF",0,1,NULL,0);if(r<0)return r;}
    if(!main){r=Add(tree,"BEEXEC-SYSTEM","osdmain.elf",78736,0,NULL,0);if(r<0)return r;tree->entry[tree->count-1].loader=1;}
    if(!helper){r=Add(tree,"SYS-CONF","endvdpl.irx",128,0,NULL,0);if(r<0)return r;tree->entry[tree->count-1].loader=2;}
    if(strcmp(legacy,"osdmain.elf")){
        char path[64];int exists=0;snprintf(path,sizeof(path),"BEEXEC-SYSTEM/%s",legacy);
        for(i=0;i<tree->count;i++)if(!strcmp(tree->entry[i].path,path))exists=1;
        if(!exists){r=Add(tree,"BEEXEC-SYSTEM",legacy,78736,0,NULL,0);if(r<0)return r;tree->entry[tree->count-1].loader=1;}
    }
    return 0;
}
static unsigned long long Round(unsigned long long n,unsigned int unit)
{return ((n+unit-1)/unit)*unit;}
static unsigned long long Needed(const Tree *tree)
{
    unsigned int i,j;unsigned long long bytes=0;
    /* 512-byte directory entries, two dot entries, 1024-byte card clusters. */
    for(i=0;i<=tree->count;i++) {
        const char *parent=i==tree->count?"":tree->entry[i].path;unsigned int children=2;
        if(i<tree->count && !tree->entry[i].directory){bytes+=Round(tree->entry[i].size,1024);continue;}
        for(j=0;j<tree->count;j++) {
            const char *slash=strrchr(tree->entry[j].path,'/');
            if((!*parent && !slash) || (slash && (unsigned int)(slash-tree->entry[j].path)==strlen(parent) && !strncmp(tree->entry[j].path,parent,strlen(parent))))children++;
        }
        bytes+=Round((unsigned long long)children*512,1024);
    }
    return bytes;
}
static int USBEndpoint(Endpoint *ep)
{
    int i,count=0;char path[32];iox_stat_t stat;
    memset(ep,0,sizeof(*ep));ep->usb=1;
    for(i=0;i<8;i++){
        snprintf(path,sizeof(path),"mass%d:/",i);
        if(fileXioGetStat(path,&stat)>=0 && FIO_S_ISDIR(stat.mode)){
            snprintf(ep->root,sizeof(ep->root),"mass%d:",i);count++;
        }
    }
    if(count!=1){
        ShowMessageBox(SYS_UI_LBL_OK,-1,-1,-1,count?"More than one USB volume detected. Connect only the FAT32 or exFAT USB stick you want to use.":"No USB stick detected. Insert a compatible FAT32 or exFAT USB stick, wait for it to be ready, then retry.",SYS_UI_LBL_ERROR);
        return -ENODEV;
    }
    return 0;
}
/* Recognise only our exact folder scheme, allowing FAT's case-insensitivity
   so old lowercase "back up" folders remain restorable without renaming them. */
static int BackupNumber(const char *name,unsigned int *number)
{
    char prefix[8];const unsigned char *p;unsigned int value=0;
    if(strlen(name)<7)return 0;
    memcpy(prefix,name,7);prefix[7]=0;
    if(!ASCIIEqual(prefix,"Back Up"))return 0;
    if(!name[7]){*number=0;return 1;}
    if(name[7]!=' ' || name[8]<'1' || name[8]>'9')return 0;
    p=(const unsigned char*)name+8;
    while(*p){
        if(*p<'0' || *p>'9')return 0;
        if(value>(0xffffffffu-(*p-'0'))/10)return -ERANGE;
        value=value*10+(*p++-'0');
    }
    *number=value;return 1;
}
static int BackupOrder(const void *left,const void *right)
{
    const USBBackup *a=left,*b=right;
    return a->number<b->number?-1:a->number>b->number?1:strcmp(a->name,b->name);
}
static int FindUSBBackups(const Endpoint *usb,USBBackups *list)
{
    char root[16];iox_dirent_t dir;int fd,r,closed;
    snprintf(root,sizeof(root),"%.6s/",usb->root);
    Stage("Check existing USB backups",root);
    fd=fileXioDopen(root);if(fd<0)return fd;
    while((r=fileXioDread(fd,&dir))>0){
        unsigned int number;USBBackup *entry;
        if(!memchr(dir.name,0,sizeof(dir.name))){r=-EINVAL;break;}
        r=BackupNumber(dir.name,&number);if(r<0)break;if(!r)continue;
        if(!list->any || number>list->highest)list->highest=number;
        list->any=1;
        /* Files with matching names also reserve their number: never overwrite. */
        if(!FIO_S_ISDIR(dir.stat.mode))continue;
        if(list->count>=CT_LIMIT){r=-E2BIG;break;}
        entry=realloc(list->entry,(list->count+1)*sizeof(USBBackup));
        if(!entry){r=-ENOMEM;break;}list->entry=entry;
        list->entry[list->count].number=number;
        snprintf(list->entry[list->count].name,32,"%s",dir.name);
        list->count++;
    }
    closed=fileXioDclose(fd);
    if(r<0)return r;
    if(closed<0)return closed;
    if(list->count>1)qsort(list->entry,list->count,sizeof(USBBackup),BackupOrder);
    return 0;
}
static int NewUSBBackup(Endpoint *usb)
{
    USBBackups list={0};char root[64];int r;unsigned int number;
    r=FindUSBBackups(usb,&list);
    if(r>=0 && list.any && list.highest==0xffffffffu)r=-ERANGE;
    if(r>=0){
        number=list.any?list.highest+1:0;
        if(number)snprintf(root,sizeof(root),"%.6s/Back Up %u",usb->root,number);
        else snprintf(root,sizeof(root),"%.6s/Back Up",usb->root);
        strcpy(usb->root,root);
    }
    free(list.entry);return r;
}
static int SelectUSBBackup(Endpoint *usb)
{
    USBBackups list={0};char message[240],root[64];unsigned int index=0;int r,choice;
    r=FindUSBBackups(usb,&list);if(r<0)goto done;
    if(!list.count){
        ShowMessageBox(SYS_UI_LBL_OK,-1,-1,-1,"No USB backup folders found.\nExpected: Back Up, Back Up 1, Back Up 2, etc.",SYS_UI_LBL_INFO);
        r=0;goto done;
    }
    for(;;){
        snprintf(message,sizeof(message),"Select USB backup to restore:\n\n%s\nBackup %u of %u\n\nOK selects this backup.\n%s",list.entry[index].name,index+1,list.count,
                 list.count>1?"Next/Back browse the available backups.":"Cancel returns to the main menu.");
        choice=ShowMessageBox(SYS_UI_LBL_OK,list.count>1?SYS_UI_LBL_NEXT:-1,
                             list.count>1?SYS_UI_LBL_BACK:-1,SYS_UI_LBL_CANCEL,message,SYS_UI_LBL_CONFIRM);
        if(choice==1){
            snprintf(root,sizeof(root),"%.6s/%s",usb->root,list.entry[index].name);
            strcpy(usb->root,root);r=1;break;
        }
        if(choice==2 && list.count>1)index=(index+1)%list.count;
        else if(choice==3 && list.count>1)index=index?index-1:list.count-1;
        else{r=0;break;}
    }
done:free(list.entry);return r;
}
static int USBFree(const Endpoint *ep, unsigned long long *freebytes,unsigned int *cluster)
{
    unsigned int data[8] __attribute__((aligned(64)))={0};char device[16];int r;
    snprintf(device,sizeof(device),"%.6s/",ep->root);
    r=fileXioDevctl(device,CT_SPACE_CMD,NULL,0,data,sizeof(data));
    if(r<0 || data[0]!=1 || (data[1]!=3 && data[1]!=4) || !data[2])return -ENOTSUP;
    *cluster=data[2];*freebytes=((unsigned long long)data[5]<<32)|data[4];return 0;
}
static int CopyFile(const Endpoint *source,const Endpoint *dest,Entry *entry,
                    unsigned long long *done,unsigned long long total)
{
    unsigned int offset=0,size=entry->size,crc=crc32(0L,Z_NULL,0),boundsize;
    const unsigned char *bound=entry->loader?PreparedTransferLoader(entry->loader==2,&boundsize):NULL;
    int srcfd=-1,fd=-1,verifyfd=-1,r=0,closed;
    if(entry->loader && (!bound || boundsize!=size))return -EIO;
    Stage(entry->loader?"Install freshly bound loader":"Copy file",entry->path);
    if(!bound){srcfd=Open(source,entry->path,0);if(srcfd<0)return srcfd;}
    fd=Open(dest,entry->path,1);if(fd<0){r=fd;goto done;}
    while(offset<size){
        unsigned int amount=size-offset;if(amount>CT_CHUNK)amount=CT_CHUNK;
        if(bound)memcpy(CopyBuffer,bound+offset,amount);
        else {r=Read(source,srcfd,CopyBuffer,amount);if(r!=(int)amount){r=r<0?r:-EIO;goto done;}}
        crc=crc32(crc,CopyBuffer,amount);
        r=Write(dest,fd,CopyBuffer,amount);if(r!=(int)amount){r=r<0?r:-EIO;goto done;}
        offset+=amount;*done+=amount;
        DrawFileCopyProgressScreen(total?(float)((double)*done/total)*0.99f:0);
    }
    if(!bound){
        r=Read(source,srcfd,CopyBuffer,1);if(r!=0 || crc!=entry->crc){r=r<0?r:-EIO;goto done;}
        r=Close(source,srcfd);srcfd=-1;if(r<0)goto done;
        srcfd=Open(source,entry->path,0);if(srcfd<0){r=srcfd;goto done;}
    }
    r=Close(dest,fd);fd=-1;if(r<0)goto done;
    Stage("Read-back and compare",entry->path);
    verifyfd=Open(dest,entry->path,0);if(verifyfd<0){r=verifyfd;goto done;}
    offset=0;crc=crc32(0L,Z_NULL,0);
    while(offset<size){
        unsigned int amount=size-offset;if(amount>CT_CHUNK)amount=CT_CHUNK;
        if(bound)memcpy(CopyBuffer,bound+offset,amount);
        else {r=Read(source,srcfd,CopyBuffer,amount);if(r!=(int)amount){r=r<0?r:-EIO;goto done;}}
        r=Read(dest,verifyfd,ReadbackBuffer,amount);
        if(r!=(int)amount || memcmp(CopyBuffer,ReadbackBuffer,amount)){r=r<0?r:-EIO;goto done;}
        crc=crc32(crc,CopyBuffer,amount);offset+=amount;*done+=amount;
        DrawFileCopyProgressScreen(total?(float)((double)*done/total)*0.99f:0);
    }
    r=Read(dest,verifyfd,ReadbackBuffer,1);if(r!=0 || (!bound && crc!=entry->crc)){r=r<0?r:-EIO;goto done;}
    r=0;
done:
    if(srcfd>=0){closed=Close(source,srcfd);if(r>=0 && closed<0)r=closed;}
    if(fd>=0){closed=Close(dest,fd);if(r>=0 && closed<0)r=closed;}
    if(verifyfd>=0){closed=Close(dest,verifyfd);if(r>=0 && closed<0)r=closed;}
    return r;
}
static int Folders(const Endpoint *dest,Tree *tree)
{
    unsigned int count=0,i;unsigned char *created=calloc(tree->count?tree->count:1,1);int r=0;
    if(!created)return -ENOMEM;
    /* Newly inserted required folders may be after their children in the list. */
    for(i=0;i<tree->count;i++)if(tree->entry[i].directory)count++;
    while(count){unsigned int advanced=0;
        for(i=0;i<tree->count;i++)if(tree->entry[i].directory && !created[i]){
            char path[320];char *slash=strrchr(tree->entry[i].path,'/');unsigned int j;int parent_ready=1;
            if(slash){parent_ready=0;for(j=0;j<tree->count;j++)if(created[j] && strlen(tree->entry[j].path)==(unsigned int)(slash-tree->entry[i].path) && !strncmp(tree->entry[j].path,tree->entry[i].path,slash-tree->entry[i].path))parent_ready=1;}
            if(!parent_ready)continue;
            Stage("Create destination folder",tree->entry[i].path);Path(dest,tree->entry[i].path,path);
            r=dest->usb?fileXioMkdir(path,0777):Sync(mcMkDir(dest->port,0,path));
            if(r<0)goto done;
            created[i]=1;count--;advanced++;
        }
        if(!advanced){r=-EINVAL;goto done;}
    }
done:free(created);return r;
}
static int Attributes(const Endpoint *dest,const Tree *tree,int boot)
{
    unsigned int i;int r;
    if(dest->usb)return 0;
    /* Apply read-only/protected attributes only AFTER all child writes finish. */
    for(i=tree->count;i>0;i--){
        const Entry *e=&tree->entry[i-1];sceMcTblGetDir meta __attribute__((aligned(64)));char path[320];int flags=sceMcFileInfoAttr;
        memset(&meta,0,sizeof(meta));
        if(e->has_metadata){memcpy(&meta,e->metadata,64);flags|=sceMcFileInfoCreate|sceMcFileInfoModify;}
        else meta.AttrFile=0x8000|sceMcFile0400|sceMcFileAttrReadable|sceMcFileAttrWriteable|sceMcFileAttrExecutable|(e->directory?sceMcFileAttrSubdir:sceMcFileAttrFile|sceMcFileAttrClosed);
        if(boot && e->directory && strlen(e->path)==13 && e->path[0]=='B' && !strcmp(e->path+2,"EXEC-SYSTEM"))
            meta.AttrFile=0x8000|sceMcFile0400|sceMcFileAttrReadable|sceMcFileAttrWriteable|sceMcFileAttrExecutable|sceMcFileAttrDupProhibit|sceMcFileAttrSubdir;
        Stage("Restore PS2 attributes and dates",e->path);Path(dest,e->path,path);
        r=Sync(mcSetFileInfo(dest->port,0,path,&meta,flags));if(r<0)return r;
    }
    return 0;
}
static void Summary(const Endpoint *dest,const Tree *tree,int bound)
{
    unsigned int i,files=0,folders=0;unsigned long long bytes=0;char text[320],target[80];
    for(i=0;i<tree->count;i++)if(tree->entry[i].directory)folders++;else{files++;bytes+=tree->entry[i].size;}
    if(dest->usb)snprintf(target,sizeof(target),"USB root/%s",dest->root+7);else snprintf(target,sizeof(target),"Card %d",dest->port+1);
    snprintf(text,sizeof(text),"Operation complete.\nDestination: %s\nFolders: %u\nFiles: %u\nBytes: %llu\nRead-back verification: PASSED\n%s",target,folders,files,bytes,bound?"MagicGate loaders: freshly bound":"Source files unchanged; no Free McBoot added.");
    ShowMessageBox(SYS_UI_LBL_OK,-1,-1,-1,text,SYS_UI_LBL_INFO);
}
static void SafeUSBNotice(int backup)
{
    ShowMessageBox(SYS_UI_LBL_OK,-1,-1,-1,
                   backup?"Backup complete.\nYou can now remove the USB stick.":
                          "Restore complete.\nYou can now remove the USB stick.",SYS_UI_LBL_INFO);
}
static int StartBuffers(void)
{
    CopyBuffer=memalign(64,CT_CHUNK);ReadbackBuffer=memalign(64,CT_CHUNK);
    if(!CopyBuffer || !ReadbackBuffer){free(CopyBuffer);free(ReadbackBuffer);CopyBuffer=ReadbackBuffer=NULL;return -ENOMEM;}return 0;
}
static void Finish(Tree *tree,Tree *old)
{free(tree->entry);free(old->entry);free(CopyBuffer);free(ReadbackBuffer);CopyBuffer=ReadbackBuffer=NULL;ReleaseBackupInstallation();}
static void ToCard(int restore)
{
    Endpoint source={0},dest={0};Tree tree={0},unused={0};
    unsigned int i;unsigned long long cap,avail,required,total=0,done=0;int choice,r,locked=0,boot=1,success=0;
    char warning[400];
    DestinationChanged=0;
    Stage("Select source and destination",NULL);
    if(restore){
        if(USBEndpoint(&source)<0)return;
        r=SelectUSBBackup(&source);if(r<0){Failure(r);return;}if(!r)return;
        snprintf(warning,sizeof(warning),"Restore USB root/%s onto which memory card?",source.root+7);
        choice=ShowMessageBox(SYS_UI_LBL_SLOT1,SYS_UI_LBL_SLOT2,-1,-1,warning,SYS_UI_LBL_CONFIRM);
        if(!choice)return;
        dest.port=choice-1;
    }else{
        choice=ShowMessageBox(SYS_UI_LBL_YES,SYS_UI_LBL_NO,-1,-1,"Does the SOURCE (host) card have Free McBoot installed?\nYes: install fresh card-bound Free McBoot loaders.\nNo: copy all files and game saves without adding Free McBoot.",SYS_UI_LBL_CONFIRM);
        if(!choice)return;
        boot=choice==1;
        choice=ShowMessageBox(SYS_UI_LBL_CARD_1_TO_2,SYS_UI_LBL_CARD_2_TO_1,-1,-1,"Select duplication direction. The SOURCE card will never be modified.",SYS_UI_LBL_CONFIRM);
        if(!choice)return;
        source.port=choice-1;dest.port=1-source.port;
        r=CardStatus(source.port,1,0,&cap,&avail);if(r<0){Failure(r);return;}
    }
    if(boot && TransferTargetSupported(dest.port,0)<0)return;
    r=StartBuffers();if(r<0){Failure(r);return;}
    ShowMessageBox(-1,-1,-1,-1,"Checking source files and required space...",SYS_UI_LBL_WAIT);
    if(restore){
        unsigned long long usbfree;unsigned int cluster;
        r=USBFree(&source,&usbfree,&cluster);
        if(r<0){Stage("USB backup must be FAT32 or exFAT",NULL);goto failed;}
    }
    r=Scan(&source,&tree,restore,0);if(r<0)goto failed;
    r=CheckTree(&source,&tree,0);if(r<0)goto failed;
    if(boot){r=BootTree(&tree);if(r<0){Stage("Validate PAL Free McBoot source layout (BEEXEC-SYSTEM)",NULL);goto failed;}}
    required=Needed(&tree);
    r=CardStatus(dest.port,0,0,&cap,&avail);if(r<0)goto failed;
    /* Conservative pre-format budget; recheck real free clusters after formatting. */
    if(required>cap-cap/20){r=-ENOSPC;Stage("Backup will not fit destination; nothing formatted",NULL);goto failed;}
    if(boot){r=PrepareTransferInstallation(dest.port,0);if(r<0)goto failed;}
    if(restore)snprintf(warning,sizeof(warning),"WARNING: Card %d will be FORMATTED.\nALL existing files and saves on it will be erased.\nSource: USB root/%s (unchanged)\nRequired: %llu KB; card capacity: %llu KB\nUSB has no PS2 metadata: standard attributes/dates will be used.\nContinue?",dest.port+1,source.root+7,required/1024,cap/1024);
    else snprintf(warning,sizeof(warning),"WARNING: Card %d will be FORMATTED.\nALL existing files and saves on it will be erased.\nSource: Card %d (unchanged)\nRequired: %llu KB; card capacity: %llu KB\n%s\nContinue?",dest.port+1,source.port+1,required/1024,cap/1024,boot?"Fresh MagicGate loaders will be installed first.":"Game saves/files only. No Free McBoot will be added.");
    if(ShowMessageBox(SYS_UI_LBL_YES,SYS_UI_LBL_NO,-1,-1,warning,SYS_UI_LBL_WARNING)!=1)goto cancelled;
    /* Reject a changed destination after the user reviewed the warning. */
    r=CardStatus(dest.port,0,1,&cap,&avail);if(r<0)goto failed;
    if(!restore){r=CardStatus(source.port,1,1,&cap,&avail);if(r<0)goto failed;}
    /* Recheck ordinary source files BEFORE erasing; loader sizes have been replaced. */
    for(i=0;i<tree.count;i++)if(!tree.entry[i].directory && !tree.entry[i].loader){
        unsigned int crc;r=Checksum(&source,&tree.entry[i],&crc);if(r<0)goto failed;
        if(crc!=tree.entry[i].crc){r=-EIO;goto failed;}
    }
    WaitSema(InstallLockSema);locked=1;
    Stage("Format selected destination card",NULL);
    ShowMessageBox(-1,-1,-1,-1,"Formatting destination card. Do not remove either card or switch off power.",SYS_UI_LBL_WAIT);
    DestinationChanged=1;r=Sync(mcFormat(dest.port,0));if(r<0)goto failed;
    r=CardStatus(dest.port,1,0,&cap,&avail);if(r<0)goto failed;
    if(required>avail){r=-ENOSPC;Stage("Insufficient actual space after formatting",NULL);goto failed;}
    if(boot){r=PrepareTransferInstallation(dest.port,0);if(r<0)goto failed;}
    r=Folders(&dest,&tree);if(r<0)goto failed;
    for(i=0;i<tree.count;i++)if(!tree.entry[i].directory)total+=(unsigned long long)tree.entry[i].size*2;
    InitProgressScreen(restore?SYS_UI_LBL_RESTORING_FILES:SYS_UI_LBL_DUPLICATING);
    /* Boot helpers FIRST; source bound loaders never enter the ordinary pass. */
    for(i=0;i<tree.count;i++)if(tree.entry[i].loader){r=CopyFile(&source,&dest,&tree.entry[i],&done,total);if(r<0)goto failed;}
    for(i=0;i<tree.count;i++)if(!tree.entry[i].directory && !tree.entry[i].loader){r=CopyFile(&source,&dest,&tree.entry[i],&done,total);if(r<0)goto failed;}
    r=Attributes(&dest,&tree,boot);if(r<0)goto failed;
    DrawFileCopyProgressScreen(1.0f);Summary(&dest,&tree,boot);
    success=1;
    goto cancelled;
failed:Failure(r);
cancelled:if(locked)SignalSema(InstallLockSema);Finish(&tree,&unused);
    /* Every source/destination descriptor is closed before any removal notice. */
    if(success && restore)SafeUSBNotice(0);
}
void RunCardDuplicator(void){ToCard(0);}
void RunUSBCardRestore(void){ToCard(1);}
void RunCardUSBBackup(void)
{
    Endpoint source={0},dest={0};Tree tree={0},old={0};
    unsigned int i,cluster;unsigned long long cap,avail,freebytes,need,total=0,done=0;
    int choice,r,locked=0,success=0;char warning[320];
    Stage("Select USB backup source",NULL);
    DestinationChanged=0;
    choice=ShowMessageBox(SYS_UI_LBL_SLOT1,SYS_UI_LBL_SLOT2,-1,-1,"Copy which PS2 memory card to a new USB backup?",SYS_UI_LBL_CONFIRM);
    if(!choice)return;
    source.port=choice-1;
    r=CardStatus(source.port,1,0,&cap,&avail);if(r<0){Failure(r);return;}
    if(USBEndpoint(&dest)<0)return;
    r=NewUSBBackup(&dest);if(r<0){Failure(r);return;}
    r=StartBuffers();if(r<0){Failure(r);return;}
    ShowMessageBox(-1,-1,-1,-1,"Checking source card and USB space...",SYS_UI_LBL_WAIT);
    r=Scan(&source,&tree,1,1);if(r<0)goto failed;
    r=CheckTree(&source,&tree,0);if(r<0)goto failed;
    r=USBFree(&dest,&freebytes,&cluster);if(r<0){Stage("USB must be FAT32 or exFAT and free-space query must succeed",NULL);goto failed;}
    /* Conservative for both formats: at most five 32-byte entries per child
       for our <=31-byte ASCII names, plus cluster-rounded directory space. */
    need=cluster+Round(((unsigned long long)tree.count+2)*160,cluster);
    for(i=0;i<tree.count;i++)need+=tree.entry[i].directory?Round(((unsigned long long)tree.count+2)*160,cluster):Round(tree.entry[i].size,cluster);
    /* Existing backups are NEVER removed or counted as reusable space. */
    if(need>freebytes){r=-ENOSPC;Stage("Not enough USB space; existing backup untouched",NULL);goto failed;}
    snprintf(warning,sizeof(warning),"Source: Card %d (unchanged)\nDestination: USB root/%s\nA new backup folder will be created.\nExisting backups remain untouched.\nUSB will NEVER be formatted.\nContinue?",source.port+1,dest.root+7);
    if(ShowMessageBox(SYS_UI_LBL_YES,SYS_UI_LBL_NO,-1,-1,warning,SYS_UI_LBL_WARNING)!=1)goto cancelled;
    r=CardStatus(source.port,1,1,&cap,&avail);if(r<0)goto failed;
    r=CheckTree(&source,&tree,1);if(r<0)goto failed;
    r=USBFree(&dest,&freebytes,&cluster);if(r<0 || need>freebytes){r=-ENOSPC;goto failed;}
    WaitSema(InstallLockSema);locked=1;
    /* mkdir must succeed on a NEW folder. A collision fails without erasing it. */
    Stage("Create new USB backup folder",dest.root);
    r=fileXioMkdir(dest.root,0777);if(r<0)goto failed;
    DestinationChanged=1;
    r=Folders(&dest,&tree);if(r<0)goto failed;
    for(i=0;i<tree.count;i++)if(!tree.entry[i].directory)total+=(unsigned long long)tree.entry[i].size*2;
    InitProgressScreen(SYS_UI_LBL_BACKING_UP);
    for(i=0;i<tree.count;i++)if(!tree.entry[i].directory){r=CopyFile(&source,&dest,&tree.entry[i],&done,total);if(r<0)goto failed;}
    r=CheckTree(&dest,&tree,1);if(r<0)goto failed;
    DrawFileCopyProgressScreen(1.0f);Summary(&dest,&tree,0);
    success=1;
    goto cancelled;
failed:Failure(r);
cancelled:if(locked)SignalSema(InstallLockSema);Finish(&tree,&old);
    /* FatFs closes flush file data/metadata synchronously; all close results
       and final read-back checks have succeeded before this notice is shown. */
    if(success)SafeUSBNotice(1);
}
void GetCardInformation(unsigned int port,char *text,unsigned int length)
{
    unsigned long long cap,freebytes;Endpoint card={0};Tree tree={0};int r,pal=0,config=0,type,formatted,kb;unsigned int i;
    card.port=port;
    r=CardStatus(port,0,0,&cap,&freebytes);
    if(r<0){snprintf(text,length,"Card %u: No recognised PS2 card",port+1);return;}
    r=Sync(mcGetInfo(port,0,&type,&kb,&formatted));
    if(r<-2 || type!=MC_TYPE_PS2){snprintf(text,length,"Card %u: No recognised PS2 card",port+1);return;}
    if(!formatted){snprintf(text,length,"Card %u: %llu MB | Unformatted\nFMCB files: unavailable until formatted",port+1,cap/(1024*1024));return;}
    r=ScanDirectory(&card,&tree,"BEEXEC-SYSTEM",0,1);
    if(r>=0)for(i=0;i<tree.count;i++)if(MainLoader(tree.entry[i].path))pal=1;
    free(tree.entry);memset(&tree,0,sizeof(tree));
    r=ScanDirectory(&card,&tree,"SYS-CONF",0,1);
    if(r>=0)for(i=0;i<tree.count;i++)if(!strcmp(tree.entry[i].path,"SYS-CONF/FREEMCB.CNF"))config=1;
    free(tree.entry);
    snprintf(text,length,"Card %u: %llu MB | Used %llu KB | Free %llu KB\nFMCB: PAL loader %s | Config %s (files detected only)",port+1,cap/(1024*1024),(cap-freebytes)/1024,freebytes/1024,pal?"found":"not found",config?"found":"not found");
}
