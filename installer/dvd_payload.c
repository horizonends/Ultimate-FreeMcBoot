#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include "dvd_payload.h"
#include "dvd_index.h"
extern const unsigned char DVDBlob[];
struct DVDFile { const unsigned char *data; unsigned int size,pos; };
const unsigned char *DVDGetResource(const char *path,unsigned int *size) {
    unsigned int i;
    for(i=0;i<sizeof(DVDResources)/sizeof(DVDResources[0]);++i)
        if(!strcmp(path,DVDResources[i].path)) {
            *size=DVDResources[i].size;
            return DVDBlob+DVDResources[i].offset;
        }
    errno=ENOENT; return NULL;
}
DVDFile *DVDOpen(const char *path,const char *mode) {
    const unsigned char *data;
    unsigned int size;
    DVDFile *f;
    if(strcmp(mode,"rb") && strcmp(mode,"r")) { errno=EROFS; return NULL; }
    if(!(data=DVDGetResource(path,&size))) return NULL;
    if(!(f=malloc(sizeof(*f)))) { errno=ENOMEM; return NULL; }
    f->data=data; f->size=size; f->pos=0; return f;
}
size_t DVDRead(void *out,size_t size,size_t count,DVDFile *f) {
    size_t bytes;
    if(!size || !count) return 0;
    if(count > (size_t)-1/size) { errno=EINVAL; return 0; }
    bytes=size*count;
    if(bytes>f->size-f->pos) bytes=f->size-f->pos;
    memcpy(out,f->data+f->pos,bytes); f->pos+=bytes;
    return bytes/size;
}
int DVDSeek(DVDFile *f,long offset,int whence) {
    long pos;
    if(whence==SEEK_SET) pos=offset;
    else if(whence==SEEK_CUR) pos=(long)f->pos+offset;
    else if(whence==SEEK_END) pos=(long)f->size+offset;
    else { errno=EINVAL; return -1; }
    if(pos<0 || (unsigned long)pos>f->size) { errno=EINVAL; return -1; }
    f->pos=pos; return 0;
}
long DVDTell(DVDFile *f) { return f->pos; }
int DVDGetChar(DVDFile *f) { return f->pos<f->size ? f->data[f->pos++] : EOF; }
int DVDError(DVDFile *f) { return 0; }
void DVDRewind(DVDFile *f) { f->pos=0; }
int DVDClose(DVDFile *f) { free(f); return 0; }
