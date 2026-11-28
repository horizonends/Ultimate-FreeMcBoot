int MCToolsStartMCInfo(int port, int slot)
{
    struct MCTools_GetMCInfoRPCReqData *request;
    int result;
    if (MCInfoPending || SifCheckStatRpc(&MCTOOLS_rpc_cd)) return -EBUSY;
    request = (struct MCTools_GetMCInfoRPCReqData *)TransmitBuffer;
    request->port = port;
    request->slot = slot;
    request->SpecData = NULL; /* Server returns specs in the RPC response. */
    result = SifCallRpc(&MCTOOLS_rpc_cd, MCTOOLS_GetMCInfo, SIF_RPC_M_NOWAIT,
        request, sizeof(*request), ReceiveBuffer,
        sizeof(struct MCTools_GetMCInfoRPCResData), NULL, NULL);
    /* GetMCInfo does not use the unrelated cluster-alignment DMA callback. */
    if (result >= 0) MCInfoPending = 1;
    return result;
}

int MCToolsPollMCInfo(struct MCTools_McSpecData *spec, int *result)
{
    struct MCTools_GetMCInfoRPCResData *response;
    if (!MCInfoPending) return -EINVAL;
    if (SifCheckStatRpc(&MCTOOLS_rpc_cd)) return 0;
    response = (struct MCTools_GetMCInfoRPCResData *)ReceiveBuffer;
    *result = response->result;
    memcpy(spec, &response->SpecData, sizeof(*spec));
    MCInfoPending = 0;
    return 1;
}
