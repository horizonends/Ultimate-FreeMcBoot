#ifndef ULTIMATE_CARD_INFO_H
#define ULTIMATE_CARD_INFO_H
enum CardInfoState { CARDINFO_CHECKING, CARDINFO_READY, CARDINFO_ABSENT, CARDINFO_UNAVAILABLE, CARDINFO_SLOW };
struct CardInfoSnapshot {
    int state, formatted, loader, config, busy;
    unsigned int capacityKB, freeKB;
};
const struct CardInfoSnapshot *CardInfoGet(int port);
/* Menu-only, read-only, one outstanding request; never waits for a card. */
void CardInfoTick(unsigned short frame, int allowNewQueries);
const char *CardInfoText(int port);
int CardInfoPause(void);
void CardInfoReset(void);
#endif
