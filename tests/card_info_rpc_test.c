#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#define SIF_RPC_M_NOWAIT 1
#define MCTOOLS_GetMCInfo 3
struct MCTools_McSpecData {unsigned short PageSize,BlockSize;int CardSize;};
struct MCTools_GetMCInfoRPCReqData {int port,slot;struct MCTools_McSpecData *SpecData;};
struct MCTools_GetMCInfoRPCResData {int result;struct MCTools_McSpecData SpecData;};
static int MCTOOLS_rpc_cd,MCInfoPending,busy,calls,submitResult;
static unsigned char TransmitBuffer[1024] __attribute__((aligned(64)));
static unsigned char ReceiveBuffer[64] __attribute__((aligned(64)));
static int SifCheckStatRpc(int*cd){return busy;}
static int SifCallRpc(int*cd,int command,int mode,void*tx,int txSize,void*rx,int rxSize,void*end,void*data){
    struct MCTools_GetMCInfoRPCReqData *request=tx;
    assert(mode==SIF_RPC_M_NOWAIT && command==MCTOOLS_GetMCInfo);
    assert(txSize==sizeof(*request) && rxSize==sizeof(struct MCTools_GetMCInfoRPCResData));
    assert(request->port==1 && request->slot==0 && request->SpecData==NULL);
    assert(end==NULL && data==NULL && !busy);calls++;
    if(submitResult>=0)busy=1;
    return submitResult;
}
#include "card_info_rpc_actual.inc"
int main(void){
    struct MCTools_McSpecData spec={0};int result=99;
    struct MCTools_GetMCInfoRPCResData *response=(void*)ReceiveBuffer;
    assert(MCToolsPollMCInfo(&spec,&result)==-EINVAL && result==99);
    busy=1;assert(MCToolsStartMCInfo(1,0)==-EBUSY && !calls);busy=0;
    submitResult=-5;assert(MCToolsStartMCInfo(1,0)==-5 && !MCInfoPending);
    submitResult=0;assert(MCToolsStartMCInfo(1,0)==0 && MCInfoPending);
    assert(MCToolsStartMCInfo(1,0)==-EBUSY && calls==2);
    assert(MCToolsPollMCInfo(&spec,&result)==0 && result==99);
    response->result=0;response->SpecData.PageSize=512;response->SpecData.CardSize=32768;
    busy=0;assert(MCToolsPollMCInfo(&spec,&result)==1 && result==0);
    assert(spec.PageSize==512 && spec.CardSize==32768 && !MCInfoPending);
    assert(MCToolsPollMCInfo(&spec,&result)==-EINVAL);
    puts("PASS: actual capacity RPC uses NOWAIT, no alignment callback, retains busy ownership and reads only completed responses.");
    return 0;
}
