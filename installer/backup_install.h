#ifndef BACKUP_INSTALL_H
#define BACKUP_INSTALL_H
int PrepareBackupInstallation(unsigned char port, unsigned char slot);
int PrepareTransferInstallation(unsigned char port, unsigned char slot);
int TransferTargetSupported(unsigned char port, unsigned char slot);
const unsigned char *PreparedTransferLoader(int helper, unsigned int *size);
void ShowBackupInstallationSummary(unsigned char port);
int PerformBackupInstallation(unsigned char port, unsigned char slot);
void ReleaseBackupInstallation(void);
void ReportBackupInstallationError(int result);
int BackupTargetSupported(unsigned char port, unsigned char slot);
int BindBackupKELF(void *buffer, unsigned int size, unsigned char port, unsigned char slot);
int RemoveBackupTargetFolder(unsigned char port, const char *folder);
const char *GetRequiredBackupBootName(void);
#endif
