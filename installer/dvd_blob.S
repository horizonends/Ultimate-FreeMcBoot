#ifdef BACKUP_HOST_TEST
.section .data
#else
.section .rodata
#endif
.balign 64
.global DVDBlob
.global DVDBlobEnd
DVDBlob:
.incbin "resources/dvd-payload.bin"
DVDBlobEnd:
