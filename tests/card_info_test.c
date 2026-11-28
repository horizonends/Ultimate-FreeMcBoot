#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define CARDINFO_HOST_TEST
#define MC_TYPE_PS2 2
typedef struct {char EntryName[32];} sceMcTblGetDir;
struct MCTools_McSpecData {unsigned short PageSize,BlockSize;int CardSize;};
static int nativeBusy,capacityBusy,nativeDelay,capacityDelay,nativeCalls,capacityCalls;
static int mockType=2,mockFormat=1,mockResult,mockPages=16384,mockPageSize=512;
static int mockFree=4000,mockLoader=1,mockConfig=1,changed,busyOther;
static int *savedType,*savedFree,*savedFormat,job;
static sceMcTblGetDir *savedEntries;
static int mcGetInfo(int p,int s,int*t,int*f,int*fmt){
    if(busyOther)return 7;
    assert(!nativeBusy && !capacityBusy);nativeCalls++;nativeBusy=1;job=1;
    savedType=t;savedFree=f;savedFormat=fmt;return 0;
}
static int mcGetDir(int p,int s,const char*path,int mode,int count,sceMcTblGetDir*e){
    assert(!nativeBusy && !capacityBusy);assert(!mode && count<=4);
    nativeCalls++;nativeBusy=1;job=strstr(path,"osd")?2:3;savedEntries=e;return 0;
}
static int mcSync(int mode,void*cmd,int*result){
    assert(mode==1); /* A blocking call fails this regression immediately. */
    if(!nativeBusy)return -1;
    if(nativeDelay<0)return 0;
    if(nativeDelay>0){nativeDelay--;return 0;}
    nativeBusy=0;
    if(job==1){*savedType=mockType;*savedFree=mockFree;*savedFormat=mockFormat;
        *result=changed?-1:mockResult;changed=0;
    }else{*result=(job==2?mockLoader:mockConfig)?1:0;
        if(*result)strcpy(savedEntries[0].EntryName,job==2?(mockLoader==2?"osd130.elf":"osdmain.elf"):"FREEMCB.CNF");
    }return 1;
}
static int MCToolsStartMCInfo(int p,int s){
    assert(!nativeBusy && !capacityBusy);capacityCalls++;capacityBusy=1;return 0;
}
static int MCToolsPollMCInfo(struct MCTools_McSpecData*spec,int*result){
    if(!capacityBusy)return -1;
    if(capacityDelay<0)return 0;
    if(capacityDelay>0){capacityDelay--;return 0;}
    capacityBusy=0;spec->PageSize=mockPageSize;spec->CardSize=mockPages;*result=0;return 1;
}
#include "../installer/card_info.c"

typedef uint32_t u32;
#include "../installer/UI.h"
#define PAD_UP 1
#define PAD_DOWN 2
#define PAD_LEFT 4
#define PAD_RIGHT 8
#define PAD_R1 16
#define PAD_L1 32
static u32 SelectButton=64,CancelButton=128;
static int UIDrawGlobal,inputFrame,draws,upSeen,downSeen,selectorSeen,transitions;
static int ReadCombinedPadStatus(void){assert(inputFrame<1000);inputFrame++;return inputFrame==50?PAD_R1:inputFrame==60?PAD_L1:inputFrame==450?SelectButton:0;}
static int ReadCombinedPadStatus_raw(void){return inputFrame==300?PAD_DOWN:inputFrame==350?PAD_UP:0;}
void UIDrawMenu(struct UIMenu*m,unsigned short frame,short x,short y,short selected){
    draws++;assert(selected>=0 && m->items[selected].type==MITEM_BUTTON);
    selectorSeen=1;if(inputFrame==300 && selected==2)downSeen=1;
    if(inputFrame==350 && selected==1)upSeen=1;
}
void UITransition(struct UIMenu*m,int type,int option){transitions++;}
static void SyncFlipFB(int*g){}
#include "menu_actual.inc"
static int Callback(struct UIMenu*m,unsigned short frame,int selection,u32 pad){CardInfoTick(frame,1);return 0;}
static void Fixture(void){
    nativeBusy=capacityBusy=nativeDelay=capacityDelay=nativeCalls=capacityCalls=0;
    mockType=2;mockFormat=1;mockResult=0;mockPages=16384;mockPageSize=512;
    mockFree=4000;mockLoader=mockConfig=1;changed=busyOther=0;
    stage=pending=port=paused=0;ticks=started=nextQuery=0;
    memset(cards,0,sizeof(cards));transitions=0;
    strcpy(rows[0],"Card 1: Checking...");strcpy(rows[1],"Card 2: Checking...");
    CardInfoReset();
}
static void Ticks(int count){while(count--)CardInfoTick(1,1);}
int main(void){
    int result; struct UIMenuItem items[]={{.type=MITEM_LABEL},
        {.type=MITEM_BUTTON,.id=2},{.type=MITEM_BUTTON,.id=3},{.type=MITEM_TERMINATOR}};
    struct UIMenu menu={.items=items};
    Fixture();CardInfoTick(0,1);assert(nativeCalls==0);Ticks(180);
    assert(strstr(rows[0],"8MB") && strstr(rows[0],"Used 4192KB / Free 4000KB"));
    assert(strstr(rows[0],"Loader + config") && strstr(rows[1],"Loader + config"));
    assert(CardInfoPause());puts("PASS 1: frame zero safe; both slots asynchronously report capacity/usage/FMCB.");
    Fixture();nativeDelay=-1;inputFrame=draws=upSeen=downSeen=selectorSeen=0;
    result=UIExecMenu(&menu,0,NULL,Callback);
    assert(result==2 && draws>=400 && selectorSeen && upSeen && downSeen && !transitions);
    assert(strstr(rows[0],"menu remains available") && nativeCalls==1);
    assert(!CardInfoPause());CardInfoReset();assert(pending && nativeBusy);
    nativeDelay=0;assert(CardInfoPause());assert(!pending);
    puts("PASS 2: actual UI loop highlights/navigates/selects through an indefinitely stalled native query; writer gate/drain safe.");
    Fixture();capacityDelay=-1;Ticks(400);assert(capacityBusy && pending);
    assert(!CardInfoPause() && capacityCalls==1);
    capacityDelay=0;assert(CardInfoPause());CardInfoReset();Ticks(10);
    assert(capacityCalls==2);assert(CardInfoPause());
    puts("PASS 3: stalled capacity query never blocks; gated operations resume after completion.");
    Fixture();mockType=0;mockResult=-3;Ticks(180);
    assert(strstr(rows[0],"No recognised") && strstr(rows[1],"No recognised") && !capacityCalls);
    assert(CardInfoPause());puts("PASS 4: absent cards skip capacity and directory calls.");
    Fixture();mockFormat=0;Ticks(180);assert(strstr(rows[0],"8MB - Unformatted") && nativeCalls==2);
    assert(CardInfoPause());puts("PASS 5: unformatted cards do not query directories.");
    Fixture();mockPageSize=1024;Ticks(180);assert(strstr(rows[0],"Capacity unavailable"));
    assert(CardInfoPause());puts("PASS 6: invalid capacity is not guessed.");
    Fixture();mockLoader=mockConfig=0;Ticks(180);assert(strstr(rows[0],"No loader"));
    assert(CardInfoPause());puts("PASS 7: game-save cards have no false FMCB claim.");
    Fixture();mockLoader=2;changed=1;Ticks(180);assert(strstr(rows[0],"Loader + config"));
    assert(nativeCalls==7 && CardInfoPause());puts("PASS 8: changed-card retry and legacy PAL loader detection.");
    Fixture();Ticks(5);assert(nativeBusy);CardInfoTick(1,0);assert(!nativeBusy && nativeCalls==1 && !capacityCalls);
    Ticks(5);assert(CardInfoPause());puts("PASS 9: switching away drains pending request without starting another.");
    Fixture();busyOther=1;Ticks(20);assert(!pending && nativeCalls==0 && strstr(rows[0],"unavailable"));
    assert(CardInfoPause());puts("PASS 10: positive libmc busy IDs are not mistaken for owned requests.");
    Fixture();Ticks(2);assert(CardInfoPause());Ticks(1000);assert(!nativeCalls);
    CardInfoReset();Ticks(8);assert(nativeCalls>0 && CardInfoPause());
    puts("PASS 11: pause between queries prevents new work; reset resumes cache refresh.");
    Fixture();mockPages=128*2048;mockFree=128*1024-300;Ticks(180);
    assert(CardInfoGet(0)->state==CARDINFO_READY && CardInfoGet(0)->capacityKB==128*1024);
    assert(CardInfoGet(0)->loader && CardInfoGet(0)->config && CardInfoPause());
    puts("PASS 12: live structured card-picture data reports 128MB, free space and FMCB files.");
    Fixture();mockPages=16*2048;Ticks(180);
    assert(CardInfoGet(1)->capacityKB==16*1024 && CardInfoPause());
    puts("PASS 13: live size is detected, not an 8MB label baked into the picture.");
    return 0;
}
