#ifndef DVD_PAYLOAD_H
#define DVD_PAYLOAD_H
#include <stddef.h>
typedef struct DVDFile DVDFile;
const unsigned char *DVDGetResource(const char *path, unsigned int *size);
DVDFile *DVDOpen(const char *path, const char *mode);
size_t DVDRead(void *out,size_t size,size_t count,DVDFile *file);
int DVDSeek(DVDFile *file,long offset,int whence);
long DVDTell(DVDFile *file);
int DVDGetChar(DVDFile *file);
int DVDError(DVDFile *file);
void DVDRewind(DVDFile *file);
int DVDClose(DVDFile *file);
#endif
