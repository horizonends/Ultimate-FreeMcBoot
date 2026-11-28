#ifdef BACKUP_HOST_TEST
#include "../tests/ps2_mock.h"
#else
#include <kernel.h>
#include <fileXio_rpc.h>
#include <libmc.h>
#include <libsecr-common.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/fcntl.h>
#include <zlib.h>
#include <libgs.h>
#include "main.h"
#include "system.h"
#include "mctools_rpc.h"
#include "UI.h"
#include "menu.h"
#include "backup_install.h"
#endif
#include "backup_manifest.h"
#ifdef DVD_BUILD
#include "dvd_payload.h"
/* Only the payload reader uses these memory-backed, read-only file operations. */
#define FILE DVDFile
#define fopen DVDOpen
#define fread DVDRead
#define fseek DVDSeek
#define ftell DVDTell
#define rewind DVDRewind
#define fgetc DVDGetChar
#define ferror DVDError
#define fclose DVDClose
static int DVDSourceGetStat(const char *path,iox_stat_t *stat) {
    unsigned int i;
    for(i=0;i<BACKUP_DIR_COUNT;++i)
        if(!strncmp(path,"INSTALL/",8) && !strcmp(path+8,BackupDirectories[i])) {
#ifdef BACKUP_HOST_TEST
            stat->mode=S_IFDIR;
#else
            stat->mode=FIO_S_IFDIR;
#endif
            return 0;
        }
    return -ENOENT;
}
#define fileXioGetStat DVDSourceGetStat
#endif

#define COPY_CHUNK 32768u
static unsigned char *BoundLoader;
static unsigned int BoundLoaderSize;
static unsigned char BoundDVD[128] __attribute__((aligned(64)));
static unsigned char *BoundJapan[2];
static unsigned int BoundJapanSize[2];
static int InstallRegion = 1;
static int BoundPort = -1;
static int BoundSlot = -1;
extern int InstallLockSema;
static const char *LoaderPath = "BEEXEC-SYSTEM/osdmain.elf";
static const char *ExecFolder(void) { return InstallRegion == 2 ? "BAEXEC-SYSTEM" : InstallRegion == 3 ? "BIEXEC-SYSTEM" : "BEEXEC-SYSTEM"; }
static const char *DataFolder(void) { return InstallRegion == 2 ? "BADATA-SYSTEM" : InstallRegion == 3 ? "BIDATA-SYSTEM" : "BEDATA-SYSTEM"; }
void SetBackupInstallRegion(int region) { if (region >= 1 && region <= 3) InstallRegion = region; }
static const char *TargetPath(const char *source, char *out, unsigned int size)
{
    if (!strncmp(source, "BEEXEC-SYSTEM", 13))
        snprintf(out, size, "%s%s", ExecFolder(), source + 13);
    else if (!strncmp(source, "BEDATA-SYSTEM", 13))
        snprintf(out, size, "%s%s", DataFolder(), source + 13);
    else
        snprintf(out, size, "%s", source);
    return out;
}
static const char *BackupFailureStage = "Start installation";
static char BackupFailurePath[128];
static char BackupFailureDetail[96];

static void BackupStage(const char *stage, const char *path)
{
    BackupFailureStage = stage;
    snprintf(BackupFailurePath, sizeof(BackupFailurePath), "%s", path ? path : "");
    BackupFailureDetail[0] = '\0';
}

void ReportBackupInstallationError(int result)
{
    char message[512];
    snprintf(message, sizeof(message),
             "Installation failed.\nStep: %s\n%s%s\nError: %d\n%s\nPlease photograph this entire message.",
             BackupFailureStage, BackupFailurePath[0] ? "File/folder: " : "",
             BackupFailurePath, result, BackupFailureDetail);
    ShowMessageBox(SYS_UI_LBL_OK, -1, -1, -1, message, SYS_UI_LBL_ERROR);
}

static void BackupError(const char *message)
{
    ShowMessageBox(SYS_UI_LBL_OK, -1, -1, -1, message, SYS_UI_LBL_ERROR);
}

static int SourcePath(char *out, unsigned int outsize, const char *path)
{
    int n = snprintf(out, outsize, "INSTALL/%s", path);
    return n < 0 || n >= outsize ? -ENAMETOOLONG : 0;
}

void ReleaseBackupInstallation(void)
{
    free(BoundLoader);
    BoundLoader = NULL;
    free(BoundJapan[0]); free(BoundJapan[1]);
    BoundJapan[0] = BoundJapan[1] = NULL;
    BoundLoaderSize = 0;
    memset(BoundDVD, 0, sizeof(BoundDVD));
    BoundPort = -1;
    BoundSlot = -1;
}

static int TargetSupported(unsigned char port, unsigned char slot)
{
    struct MCTools_McSpecData spec;
    if ((GetConsoleRegion() != CONSOLE_REGION_EUROPE && GetConsoleRegion() != CONSOLE_REGION_USA && GetConsoleRegion() != CONSOLE_REGION_JAPAN) || GetPs2Type() != PS2_SYSTEM_TYPE_PS2) {
        BackupError("This installer requires a retail PAL, North American, or Japanese PS2.");
        return -ENODEV;
    }
    if (IsUnsupportedModel()) {
        BackupError("This PS2 has ROM 2.30 or newer and cannot boot ordinary Free McBoot. No installation or formatting was performed.");
        return -ENODEV;
    }
    if (port > 1 || slot != 0 || MCToolsGetMCInfo(port, slot, &spec) < 0 ||
        spec.CardSize <= 0 || spec.PageSize != 512 ||
        (unsigned long long)spec.CardSize * spec.PageSize < 8u * 1024u * 1024u ||
        (unsigned long long)spec.CardSize * spec.PageSize > 2ull * 1024u * 1024u * 1024u) {
        BackupError("Select a supported PS2 memory card of at least 8MB. Capacity could not be verified within the supported range.");
        return -ENODEV;
    }
    return 0;
}

int BackupTargetSupported(unsigned char port, unsigned char slot) { return TargetSupported(port, slot); }
int TransferTargetSupported(unsigned char port, unsigned char slot) { return TargetSupported(port, slot); }

const unsigned char *PreparedTransferLoader(int helper, unsigned int *size)
{
    if (!BoundLoader) return NULL;
    *size = helper ? sizeof(BoundDVD) : BoundLoaderSize;
    return helper ? BoundDVD : BoundLoader;
}

void ShowBackupInstallationSummary(unsigned char port)
{
    char message[240];
    unsigned int extra = InstallRegion == 2 ? 2 : InstallRegion == 3 ? 6 : 1;
    unsigned int bytes = InstallRegion == 2 ? 157472 : InstallRegion == 3 ? 78736 + 7056 + 6992 + 13193 + 12633 + 4129 : 78736;
    snprintf(message, sizeof(message), "Installation complete.\nDestination: Card %u\nFolders: %u\nFiles: %u\nBytes: %u\nRead-back verification: PASSED\nMagicGate loaders: freshly bound", port+1, (unsigned int)BACKUP_DIR_COUNT,
             (unsigned int)BACKUP_FILE_COUNT + extra,
             BACKUP_TOTAL_BYTES + bytes);
    ShowMessageBox(SYS_UI_LBL_OK, -1, -1, -1, message, SYS_UI_LBL_INFO);
}

/* Read and validate the entire USB payload before changing a memory card. */
static int PrepareInstallation(unsigned char port, unsigned char slot)
{
    unsigned int i, total;
    unsigned char *chunk;
    char path[256];
    FILE *source;
    size_t got;
    uLong crc;
    iox_stat_t stat;
    int result = -EIO;
    ReleaseBackupInstallation();
    if (TargetSupported(port, slot) < 0)
        return -ENODEV;
    chunk = memalign(64, COPY_CHUNK);
    if (!chunk)
        return -ENOMEM;
    /* Existing status layout; validation is read-only. */
    ShowMessageBox(-1, -1, -1, -1, "Checking MagicGate card...", SYS_UI_LBL_WAIT);
    for (i = 0; i < BACKUP_DIR_COUNT; i++) {
        if (SourcePath(path, sizeof(path), BackupDirectories[i]) < 0 ||
            fileXioGetStat(path, &stat) < 0 || !FIO_S_ISDIR(stat.mode))
            goto bad_source;
    }
    for (i = 0; i < BACKUP_FILE_COUNT; i++) {
        if (SourcePath(path, sizeof(path), BackupFiles[i].path) < 0)
            goto bad_source;
        source = fopen(path, "rb");
        if (!source)
            goto bad_source;
        crc = crc32(0L, Z_NULL, 0);
        total = 0;
        while ((got = fread(chunk, 1, COPY_CHUNK, source)) > 0) {
            total += got;
            crc = crc32(crc, chunk, got);
        }
        result = ferror(source) ? -EIO : 0;
        fclose(source);
        if (result < 0 || total != BackupFiles[i].size || (unsigned int)crc != BackupFiles[i].crc)
            goto bad_source;
    }
    SourcePath(path, sizeof(path), LoaderPath);
    source = fopen(path, "rb");
    if (!source)
        goto bad_source;
    fseek(source, 0, SEEK_END);
    BoundLoaderSize = ftell(source);
    rewind(source);
    BoundLoader = memalign(64, (BoundLoaderSize + 63) & ~63u);
    if (!BoundLoader) {
        fclose(source);
        result = -ENOMEM;
        goto done;
    }
    got = fread(BoundLoader, 1, BoundLoaderSize, source);
    fclose(source);
    if (got != BoundLoaderSize || BoundLoaderSize != 78736u)
        goto bad_source;
    /* Restore ONLY the download-form keys, then bind the supplied KELF. */
    memcpy(BoundLoader + 0x28, BackupDownloadKeys, sizeof(BackupDownloadKeys));
    result = BindBackupKELF(BoundLoader, BoundLoaderSize, port, slot);
    if (result < 0) {
        BackupError("MagicGate authentication/binding failed. No files were installed. Use a working MagicGate-compatible PS2 card.");
        result = -EEXTMGSIGNERR;
        goto done;
    }
    source = fopen("INSTALL/SYS-CONF/endvdpl.irx", "rb");
    if (!source) goto bad_source;
    got = fread(BoundDVD, 1, sizeof(BoundDVD), source);
    fclose(source);
    if (got != sizeof(BoundDVD)) goto bad_source;
    /* The DVD loader helper also carries destination-card MagicGate keys. */
    memcpy(BoundDVD + 0x28, BackupDVDDownloadKeys, sizeof(BackupDVDDownloadKeys));
    result = BindBackupKELF(BoundDVD, sizeof(BoundDVD), port, slot);
    if (result < 0) {
        BackupError("The DVD loader helper could not be bound to this MagicGate card. No card files were changed.");
        result = -EEXTMGSIGNERR;
        goto done;
    }
#ifdef DVD_BUILD
    if (InstallRegion == 3) {
        static const char *names[] = {"REGION/OSDSYS.XLF", "REGION/OSD110.XLF"};
        static const unsigned int expected[] = {7056, 6992};
        static const char *drivers[] = {"REGION/DEV9.IRX", "REGION/ATAD.IRX", "REGION/HDDLOAD.IRX"};
        static const unsigned int driverSizes[] = {13193, 12633, 4129};
        for (i = 0; i < 2; i++) {
            const unsigned char *data = DVDGetResource(names[i], &BoundJapanSize[i]);
            if (!data || BoundJapanSize[i] != expected[i]) goto bad_source;
            BoundJapan[i] = memalign(64, (BoundJapanSize[i] + 63) & ~63u);
            if (!BoundJapan[i]) { result = -ENOMEM; goto done; }
            memcpy(BoundJapan[i], data, BoundJapanSize[i]);
            if (BindBackupTwinKELF(BoundJapan[i], BoundJapanSize[i], BoundLoader) < 0) goto bad_source;
        }
        for (i = 0; i < 3; i++) {
            unsigned int size;
            if (!DVDGetResource(drivers[i], &size) || size != driverSizes[i]) goto bad_source;
        }
    }
#endif
    BoundPort = port;
    BoundSlot = slot;
    result = 0;
    goto done;
bad_source:
    BackupError("The backup payload is missing or changed. Restore the complete INSTALL folder from this release. No card files were changed.");
    result = -EIO;
done:
    free(chunk);
    if (result < 0)
        ReleaseBackupInstallation();
    return result;
}

int PrepareBackupInstallation(unsigned char port, unsigned char slot) { return PrepareInstallation(port, slot); }
int PrepareTransferInstallation(unsigned char port, unsigned char slot) { return PrepareInstallation(port, slot); }

static int CopyAndVerify(unsigned char port, unsigned char slot, const struct BackupFile *entry,
                         const unsigned char *bound, unsigned int *completed, unsigned int totalwork)
{
    char path[256], target[256];
    unsigned char *chunk, *verify;
    FILE *source = NULL;
    unsigned int offset, amount;
    int fd = -1, readfd = -1, result, synced;
    uLong crc = crc32(0L, Z_NULL, 0);
    BackupStage("Allocate copy/read-back buffers", entry->path);
    chunk = memalign(64, COPY_CHUNK);
    verify = memalign(64, COPY_CHUNK);
    if (!chunk || !verify) { result = -ENOMEM; goto done; }
    BackupStage("Open backup payload", entry->path);
    if (SourcePath(path, sizeof(path), entry->path) < 0) { result = -EINVAL; goto done; }
    TargetPath(entry->path, target, sizeof(target));
    if (!bound && !(source = fopen(path, "rb"))) { result = -EIO; goto done; }
    BackupStage("Create card file", entry->path);
    result = mcOpen(port, slot, target, O_WRONLY | O_CREAT | O_TRUNC);
    if (result < 0) goto done;
    mcSync(0, NULL, &fd);
    if (fd < 0) { result = fd; goto done; }
    for (offset = 0; offset < entry->size; offset += amount) {
        amount = entry->size - offset;
        if (amount > COPY_CHUNK) amount = COPY_CHUNK;
        BackupStage("Read backup payload", entry->path);
        if (bound) memcpy(chunk, bound + offset, amount);
        else if (fread(chunk, 1, amount, source) != amount) { result = -EIO; goto done; }
        crc = crc32(crc, chunk, amount);
        BackupStage("Write card file", entry->path);
        result = mcWrite(fd, chunk, amount);
        if (result < 0) goto done;
        mcSync(0, NULL, &synced);
        if (synced != amount) {
            snprintf(BackupFailureDetail, sizeof(BackupFailureDetail), "Offset: %u. Bytes: %d; expected: %u.", offset, synced, amount);
            result = synced < 0 ? synced : -EIO; goto done;
        }
        *completed += amount;
        DrawFileCopyProgressScreen(*completed >= totalwork ? 0.99f : (float)*completed / totalwork);
    }
    BackupStage("Verify backup checksum", entry->path);
    if (source && (fgetc(source) != EOF || ferror(source) || (unsigned int)crc != entry->crc)) { result = -EIO; goto done; }
    BackupStage("Close written card file", entry->path);
    result = mcClose(fd);
    if (result < 0) goto done;
    mcSync(0, NULL, &synced);
    fd = -1;
    if (synced < 0) { result = synced; goto done; }
    if (source) { rewind(source); }
    BackupStage("Open card file for read-back", entry->path);
    result = mcOpen(port, slot, target, O_RDONLY);
    if (result < 0) goto done;
    mcSync(0, NULL, &readfd);
    if (readfd < 0) { result = readfd; goto done; }
    crc = crc32(0L, Z_NULL, 0);
    for (offset = 0; offset < entry->size; offset += amount) {
        amount = entry->size - offset;
        if (amount > COPY_CHUNK) amount = COPY_CHUNK;
        BackupStage("Read backup for comparison", entry->path);
        if (bound) memcpy(chunk, bound + offset, amount);
        else if (fread(chunk, 1, amount, source) != amount) { result = -EIO; goto done; }
        BackupStage("Read back card file", entry->path);
        result = mcRead(readfd, verify, amount);
        if (result < 0) goto done;
        mcSync(0, NULL, &synced);
        if (synced != amount) {
            snprintf(BackupFailureDetail, sizeof(BackupFailureDetail), "Offset: %u. Bytes: %d; expected: %u.", offset, synced, amount);
            result = synced < 0 ? synced : -EIO; goto done;
        }
        BackupStage("Compare card file with backup", entry->path);
        if (memcmp(chunk, verify, amount)) { result = -EIO; goto done; }
        crc = crc32(crc, verify, amount);
        *completed += amount;
        DrawFileCopyProgressScreen(*completed >= totalwork ? 0.99f : (float)*completed / totalwork);
    }
    BackupStage("Check card file length/checksum", entry->path);
    result = mcRead(readfd, verify, 1);
    if (result < 0) goto done;
    mcSync(0, NULL, &synced);
    if (synced != 0 || (!bound && (unsigned int)crc != entry->crc)) { result = synced < 0 ? synced : -EIO; goto done; }
    result = 0;
done:
    if (fd >= 0) { mcClose(fd); mcSync(0, NULL, NULL); }
    if (readfd >= 0) { mcClose(readfd); mcSync(0, NULL, NULL); }
    if (source) fclose(source);
    free(chunk); free(verify);
    if (result < 0) DEBUG_PRINTF("Copy/verification failed: %s (%d)\n", entry->path, result);
    return result;
}

int PerformBackupInstallation(unsigned char port, unsigned char slot)
{
    unsigned int i, completed = 0, totalwork = BACKUP_TOTAL_BYTES * 2;
    int result, synced, type = -1, freeclusters = -1, formatted = -1;
    sceMcTblGetDir attrs;
    unsigned int extraClusters = InstallRegion == 2 ? 2 * 77 : InstallRegion == 3 ? 77 + 7 + 7 + 13 + 13 + 5 : 77;
    struct BackupFile alias;
    BackupStage("Check prepared MagicGate loaders", NULL);
    if (!BoundLoader || BoundPort != port || BoundSlot != slot)
        return -EEXTMGSIGNERR;
    if (BackupTargetSupported(port, slot) < 0) { ReleaseBackupInstallation(); return -ENODEV; }
    WaitSema(InstallLockSema);
    /* Check capacity BEFORE deleting anything. A full card must be formatted
       through the explicit confirmation, never silently cleared for space. */
    BackupStage("Read card status before folder setup", NULL);
    result = mcGetInfo(port, slot, &type, &freeclusters, &formatted);
    if (result < 0) goto done;
    mcSync(0, NULL, &synced);
    snprintf(BackupFailureDetail, sizeof(BackupFailureDetail), "Driver: %d. Type: %d. Formatted: %d. Free: %d KB.", synced, type, formatted, freeclusters);
    if (synced < -1 || type != MC_TYPE_PS2 || !formatted || freeclusters < 0) { result = synced < -1 ? synced : -EIO; goto done; }
    i = BACKUP_REQUIRED_BYTES + (extraClusters + 4) * 1024;
    if ((unsigned int)freeclusters * 1024 < i) {
        DisplayOutOfSpaceMessage((unsigned int)freeclusters * 1024, i);
        result = -ENOSPC; goto done;
    }
    /* Remove only the six supplied top-level payload folders; preserve unrelated saves. */
    for (i = 0; i < BACKUP_DIR_COUNT; i++) {
        if (!strchr(BackupDirectories[i], '/')) {
            BackupStage("Check/remove existing target folder", BackupDirectories[i]);
            char target[64];
            result = RemoveBackupTargetFolder(port, TargetPath(BackupDirectories[i], target, sizeof(target)));
            if (result < 0) goto done;
        }
    }
    BackupStage("Read card status after folder cleanup", NULL);
    result = mcGetInfo(port, slot, &type, &freeclusters, &formatted);
    if (result < 0) goto done;
    mcSync(0, NULL, &synced);
    snprintf(BackupFailureDetail, sizeof(BackupFailureDetail), "Driver: %d. Type: %d. Formatted: %d. Free: %d KB.", synced, type, formatted, freeclusters);
    if (synced < -1 || type != MC_TYPE_PS2 || !formatted || freeclusters < 0) { result = synced < -1 ? synced : -EIO; goto done; }
    i = BACKUP_REQUIRED_BYTES + (extraClusters + 4) * 1024;
    if ((unsigned int)freeclusters * 1024 < i) {
        DisplayOutOfSpaceMessage((unsigned int)freeclusters * 1024, i);
        result = -ENOSPC; goto done;
    }
    for (i = 0; i < BACKUP_DIR_COUNT; i++) {
        BackupStage("Create target folder", BackupDirectories[i]);
        char target[64];
        result = mcMkDir(port, slot, TargetPath(BackupDirectories[i], target, sizeof(target)));
        if (result < 0) goto done;
        mcSync(0, NULL, &synced);
        if (synced < 0 && synced != -4) { result = synced; goto done; }
    }
    memset(&attrs, 0, sizeof(attrs));
    attrs.AttrFile = sceMcFileAttrReadable | sceMcFileAttrWriteable | sceMcFileAttrExecutable |
                     sceMcFileAttrDupProhibit | sceMcFileAttrSubdir | sceMcFile0400;
    BackupStage("Set Free McBoot folder attributes", ExecFolder());
    result = mcSetFileInfo(port, slot, ExecFolder(), &attrs, sceMcFileInfoAttr);
    if (result < 0) goto done;
    mcSync(0, NULL, &synced);
    if (synced < 0) { result = synced; goto done; }
    if (InstallRegion == 2) totalwork += BoundLoaderSize * 4;
    else if (InstallRegion == 3) totalwork += (BoundLoaderSize + 7056 + 6992 + 13193 + 12633 + 4129) * 2;
    else totalwork += BoundLoaderSize * 2;
    InitProgressScreen(SYS_UI_LBL_INSTALLING);
    for (i = 0; i < BACKUP_FILE_COUNT; i++) {
        result = CopyAndVerify(port, slot, &BackupFiles[i],
                               !strcmp(BackupFiles[i].path, LoaderPath) ? BoundLoader :
                               !strcmp(BackupFiles[i].path, "SYS-CONF/endvdpl.irx") ? BoundDVD : NULL,
                               &completed, totalwork);
        if (result < 0) goto done;
    }
    {
        static const char *bootNames[3][2] = {{"osd130.elf", NULL}, {"osd120.elf", "osd130.elf"}, {"osd130.elf", NULL}};
        unsigned int j;
        for (j = 0; j < 2 && bootNames[InstallRegion-1][j]; j++) {
            char bootPath[64];
            snprintf(bootPath, sizeof(bootPath), "%s/%s", ExecFolder(), bootNames[InstallRegion-1][j]);
            alias.path = bootPath; alias.size = BoundLoaderSize; alias.crc = 0;
            result = CopyAndVerify(port, slot, &alias, BoundLoader, &completed, totalwork);
            if (result < 0) goto done;
        }
    }
#ifdef DVD_BUILD
    if (InstallRegion == 3) {
        static const char *dest[] = {"BIEXEC-SYSTEM/osdsys.elf", "BIEXEC-SYSTEM/osd110.elf", "BIEXEC-SYSTEM/dev9.irx", "BIEXEC-SYSTEM/atad.irx", "BIEXEC-SYSTEM/hddload.irx"};
        static const char *src[] = {NULL, NULL, "REGION/DEV9.IRX", "REGION/ATAD.IRX", "REGION/HDDLOAD.IRX"};
        for (i = 0; i < 5; i++) {
            const unsigned char *data;
            unsigned int size;
            if (i < 2) { data = BoundJapan[i]; size = BoundJapanSize[i]; }
            else { data = DVDGetResource(src[i], &size); if (!data) { result = -EIO; goto done; } }
            alias.path = dest[i]; alias.size = size; alias.crc = 0;
            result = CopyAndVerify(port, slot, &alias, data, &completed, totalwork);
            if (result < 0) goto done;
        }
    }
#endif
    DrawFileCopyProgressScreen(1.0f);
    result = 0;
done:
    SignalSema(InstallLockSema);
    ReleaseBackupInstallation();
    return result;
}
