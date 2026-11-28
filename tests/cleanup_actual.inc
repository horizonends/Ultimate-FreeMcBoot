int RemoveBackupTargetFolder(unsigned char port, const char *folder)
{
    static const char *allowed[] = {"APPS", "BEDATA-SYSTEM", "BEEXEC-SYSTEM", "BOOT", "POPSTARTER", "SYS-CONF"};
    char path[64], query[40];
    sceMcTblGetDir entry __attribute__((aligned(64)));
    unsigned int i;
    int result, count;
    if (port > 1 || !folder) return -EINVAL;
    for (i = 0; i < sizeof(allowed)/sizeof(allowed[0]); ++i)
        if (!strcmp(folder, allowed[i])) break;
    if (i == sizeof(allowed)/sizeof(allowed[0])) return -EPERM;
    /* Do not use fileXioGetStat for presence/type on mc:. MCMAN's getstat
       can return a positive missing-entry status without populating metadata,
       which the fileXio/iomanX path can present as success. A freshly formatted
       card was therefore incorrectly rejected as ENOTDIR (-20) at APPS.
       Native mcGetDir distinguishes zero matches from a real directory. */
    snprintf(query, sizeof(query), "/%s", folder);
    memset(&entry, 0, sizeof(entry));
    result = mcGetDir(port, 0, query, 0, 1, &entry);
    if (result < 0) return result;
    result = mcSync(0, NULL, &count);
    if (result < 0) return result;
    if (count == 0 || count == sceMcResNoEntry) return 0;
    if (count < 0) return count;
    if (count != 1 || !memchr(entry.EntryName, '\0', sizeof(entry.EntryName)) ||
        strcmp((const char *)entry.EntryName, folder)) return -EIO;
    if (!(entry.AttrFile & sceMcFileAttrSubdir)) return -ENOTDIR;
    snprintf(path, sizeof(path), "mc%d:/%s", port, folder);
    return DeleteFolder(path);
}

