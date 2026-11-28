#ifndef CARD_TRANSFER_H
#define CARD_TRANSFER_H
void RunCardDuplicator(void);
void RunCardUSBBackup(void);
void RunUSBCardRestore(void);
void GetCardInformation(unsigned int port, char *text, unsigned int length);
#endif
