#include <stdio.h>
#include <string.h>
#ifndef CARDINFO_HOST_TEST
#include <libmc.h>
#include "mctools_rpc.h"
#endif
#include "card_info.h"

enum { INFO_IDLE, INFO_TYPE, INFO_CAPACITY, INFO_LOADER, INFO_CONFIG };
static char rows[2][180] = {"Card 1: Checking...", "Card 2: Checking..."};
static int stage, pending, port, paused, type, freeKB, formatted;
static unsigned int ticks, started, nextQuery;
static unsigned int capacityKB;
static struct MCTools_McSpecData spec;
static sceMcTblGetDir entries[4] __attribute__((aligned(64)));
static int loader, config, retried;
static struct CardInfoSnapshot cards[2];

static void Finish(void)
{
    cards[port].state=CARDINFO_READY;
    cards[port].formatted=formatted;
    cards[port].loader=loader; cards[port].config=config;
    cards[port].capacityKB=capacityKB;
    cards[port].freeKB=freeKB<0?0:(unsigned int)freeKB;
    cards[port].busy=0;
    if (!formatted) {
        if (capacityKB) snprintf(rows[port],sizeof(rows[port]),"Card %d: %uMB - Unformatted",port+1,capacityKB/1024);
        else snprintf(rows[port],sizeof(rows[port]),"Card %d: Unformatted; capacity unavailable",port+1);
    } else if (capacityKB) {
        unsigned int available = freeKB < 0 ? 0 : (unsigned int)freeKB;
        unsigned int used = available <= capacityKB ? capacityKB-available : 0;
        snprintf(rows[port],sizeof(rows[port]),
            "Card %d: %uMB | Used %uKB / Free %uKB | FMCB: %s%s",
            port+1,capacityKB/1024,used,available,loader?"Loader":"No loader",config?" + config":"");
    } else {
        snprintf(rows[port],sizeof(rows[port]),
            "Card %d: Capacity unavailable | Free %dKB | FMCB: %s%s",
            port+1,freeKB,loader?"Loader":"No loader",config?" + config":"");
    }
    stage = INFO_IDLE;
    port ^= 1;
    nextQuery = ticks + 150;
}

static void Poll(void)
{
    int result, complete, i;
    if (!pending) return;
    complete = stage == INFO_CAPACITY ? MCToolsPollMCInfo(&spec,&result) : mcSync(1,NULL,&result);
    if (complete == 0) {
        if (ticks-started >= 150) {
            snprintf(rows[port],sizeof(rows[port]),"Card %d: Information query slow; menu remains available",port+1);
            cards[port].state=CARDINFO_SLOW;
        }
        /* Keep buffers alive and ownership until the request really completes. */
        return;
    }
    pending = 0;
    if (complete < 0) {
        memset(&cards[port],0,sizeof(cards[port]));
        cards[port].state=CARDINFO_UNAVAILABLE;
        snprintf(rows[port],sizeof(rows[port]),"Card %d: Information unavailable",port+1);
        stage = INFO_IDLE; port ^= 1; nextQuery=ticks+150;
        return;
    }
    if (paused) { cards[port].busy=0; stage=INFO_IDLE; return; }
    switch (stage) {
        case INFO_TYPE:
            /* GetInfo may first report a changed card; retry once, asynchronously. */
            if ((result == -1 || result == -2) && !retried) { retried=1; break; }
            if (result < -2 || type != MC_TYPE_PS2) {
                memset(&cards[port],0,sizeof(cards[port]));
                cards[port].state=CARDINFO_ABSENT;
                snprintf(rows[port],sizeof(rows[port]),"Card %d: No recognised PS2 memory card",port+1);
                stage=INFO_IDLE; port^=1; nextQuery=ticks+150;
            } else stage=INFO_CAPACITY;
            break;
        case INFO_CAPACITY:
            if (result >= 0 && spec.PageSize==512 && spec.CardSize>0 &&
                (unsigned int)spec.CardSize<=4194304U)
                capacityKB=(unsigned int)spec.CardSize/2;
            if (formatted) stage=INFO_LOADER;
            else Finish();
            break;
        case INFO_LOADER:
            for(i=0; result>0 && i<result && i<4; i++) {
                if (!strncmp((char*)entries[i].EntryName,"osdmain.elf",sizeof(entries[i].EntryName)) ||
                    !strncmp((char*)entries[i].EntryName,"osd110.elf",sizeof(entries[i].EntryName)) ||
                    !strncmp((char*)entries[i].EntryName,"osd120.elf",sizeof(entries[i].EntryName)) ||
                    !strncmp((char*)entries[i].EntryName,"osd130.elf",sizeof(entries[i].EntryName))) loader=1;
            }
            stage=INFO_CONFIG;
            break;
        case INFO_CONFIG:
            config=result>0;
            Finish();
            break;
    }
}

void CardInfoTick(unsigned short frame, int allowNewQueries)
{
    int result;
    ticks++;
    Poll();
    /* UIExecMenu calls frame zero BEFORE its first controller read/draw. */
    if (!frame || !allowNewQueries || paused || pending || ticks<nextQuery) return;
    if (stage==INFO_IDLE) {
        stage=INFO_TYPE; type=freeKB=formatted=0;
        capacityKB=0; loader=config=retried=0;
        cards[port].busy=1;
    }
    switch(stage) {
        case INFO_TYPE: result=mcGetInfo(port,0,&type,&freeKB,&formatted); break;
        case INFO_CAPACITY: result=MCToolsStartMCInfo(port,0); break;
        case INFO_LOADER:
            memset(entries,0,sizeof(entries));
            result=mcGetDir(port,0,"/BEEXEC-SYSTEM/osd*.elf",0,4,entries); break;
        case INFO_CONFIG:
            memset(entries,0,sizeof(entries));
            result=mcGetDir(port,0,"/SYS-CONF/FREEMCB.CNF",0,1,entries); break;
        default: return;
    }
    /* libmc returns a positive command ID if another request owns the client.
       Only zero means our native request was accepted. Never consume that job. */
    if (result==0 || (stage==INFO_CAPACITY && result>=0)) {
        pending=1; started=ticks;
    } else {
        memset(&cards[port],0,sizeof(cards[port]));
        cards[port].state=CARDINFO_UNAVAILABLE;
        snprintf(rows[port],sizeof(rows[port]),"Card %d: Information unavailable",port+1);
        stage=INFO_IDLE; port^=1; nextQuery=ticks+150;
    }
}

const char *CardInfoText(int slot) { return rows[slot==1?1:0]; }
const struct CardInfoSnapshot *CardInfoGet(int slot) { return &cards[slot==1?1:0]; }

int CardInfoPause(void)
{
    paused=1;
    Poll();
    /* False means no format/install/copy may begin. Never busy-wait here. */
    return !pending;
}

void CardInfoReset(void)
{
    if (pending) return;
    stage=INFO_IDLE; port=0; paused=0;
    nextQuery=ticks+5;
}
