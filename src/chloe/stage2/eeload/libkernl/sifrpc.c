/*
 * libkernl: SIF RPC, the EE end of the remote procedure calls (clients and
 * servers) carried by the SIF commands.
 */

#include <eekernel.h>
#include <sifcmd.h>
#include <sifrpc.h>
#include "libkernl_internal.h"

#define RPC_PACKET_SIZE     64
#define RPC_PACKET_COUNT    32

#define PACKET_F_TEMP       0x04    /* use the request index in the reply pool */
#define PACKET_INDEX_SHIFT  16      /* the slot of the packet, in rec_id */

#define SIF_SREG_RPCINIT    0       /* set by the IOP once its end of the RPC is up */

enum {
	RPC_REPLY_DMA,
	RPC_REPLY_CMD
};

struct rpc_data {
	int pid;                    /* request id counter */
	u_char *pkt_table;          /* requests to the IOP */
	int pkt_table_len;
	int unused1;                /* unused, but part of the layout */
	int unused2;                /* unused, but part of the layout */
	u_char *rdata_table;        /* replies to the IOP */
	int rdata_table_len;
	u_char *client_table;       /* replies indexed by the client packet slot */
	int client_table_len;
	int rdata_table_idx;
	sceSifQueueData *active_queue;
};

static int _sceSifInitCheck = 0;
static u_char _packet_buffer[RPC_PACKET_COUNT * RPC_PACKET_SIZE] __attribute__((aligned(CACHE_LINE_SIZE)));
static u_char _free_buffer[RPC_PACKET_COUNT * RPC_PACKET_SIZE] __attribute__((aligned(CACHE_LINE_SIZE)));
static u_char _free_buffer2[RPC_PACKET_COUNT * RPC_PACKET_SIZE] __attribute__((aligned(CACHE_LINE_SIZE)));
static struct rpc_data sif_rpc_data;

void _request_end(void *packet, void *data);
void _request_rdata(void *packet, void *data);
void _request_bind(void *packet, void *data);
void _request_call(void *packet, void *data);

void sceSifInitRpc(u_int mode)
{
	sceSifCmdHdr *init_pkt;

	if (_sceSifInitCheck) {
		return;
	}
	_sceSifInitCheck = 1;

	sceSifInitCmd();

	DISABLE_INTERRUPTS();
	sif_rpc_data.pkt_table = UNCACHED(_packet_buffer);
	sif_rpc_data.pkt_table_len = RPC_PACKET_COUNT;
	sif_rpc_data.unused1 = 0;
	sif_rpc_data.unused2 = 0;
	sif_rpc_data.rdata_table = UNCACHED(_free_buffer);
	sif_rpc_data.rdata_table_len = RPC_PACKET_COUNT;
	sif_rpc_data.client_table = UNCACHED(_free_buffer2);
	sif_rpc_data.client_table_len = RPC_PACKET_COUNT;
	sif_rpc_data.rdata_table_idx = 0;
	sif_rpc_data.pid = 1;

	sceSifAddCmdHandler(SIF_CMDC_RPC_END, _request_end, &sif_rpc_data);
	sceSifAddCmdHandler(SIF_CMDC_RPC_BIND, _request_bind, &sif_rpc_data);
	sceSifAddCmdHandler(SIF_CMDC_RPC_CALL, _request_call, &sif_rpc_data);
	sceSifAddCmdHandler(SIF_CMDC_RPC_RDATA, _request_rdata, &sif_rpc_data);
	ENABLE_INTERRUPTS();

	if (sceSifGetReg(SIF_SYSREG_RPCINIT)) {
		return;
	}
	/* Repeat the RPC handshake only after an IOP reset. */
	init_pkt = (sceSifCmdHdr *)&_packet_buffer[RPC_PACKET_SIZE];
	init_pkt->opt = SIF_INIT_RPC;
	sceSifSendCmd(SIF_CMDC_INIT_CMD, init_pkt, sizeof(sceSifCmdHdr), 0, 0, 0);
	while (!sceSifGetSreg(SIF_SREG_RPCINIT))
		;
	sceSifSetReg(SIF_SYSREG_RPCINIT, 1);
}

/* Allocates a request slot and assigns an id so a client can detect reuse. */
sceSifRpcPkt *_sceRpcGetPacket(struct rpc_data *rd)
{
	sceSifRpcPkt *pkt;
	int pid;
	int i;

	DISABLE_INTERRUPTS();
	pkt = (sceSifRpcPkt *)rd->pkt_table;
	for (i = 0; i < rd->pkt_table_len; i++, pkt = (sceSifRpcPkt *)((u_char *)pkt + RPC_PACKET_SIZE)) {
		if (!(pkt->rec_id & PACKET_F_ALLOC)) {
			pkt->rec_id = (i << PACKET_INDEX_SHIFT) | PACKET_F_TEMP | PACKET_F_ALLOC;
			if (++rd->pid == 1) {
				rd->pid++;
				pid = 1;
			} else {
				pid = rd->pid;
			}
			pkt->rpc_id = pid;
			pkt->pkt_addr = pkt;
			ENABLE_INTERRUPTS();
			return pkt;
		}
	}
	ENABLE_INTERRUPTS();
	return 0;
}

static void _sceRpcFreePacket(sceSifRpcPkt *pkt)
{
	pkt->rpc_id = 0;
	pkt->rec_id &= ~PACKET_F_ALLOC;
}

/* Cycles through the reply slots without waiting for DMA completion. */
static void *_sceRpcGetFPacket(struct rpc_data *rd)
{
	u_char *p;
	int index;

	index = rd->rdata_table_idx % rd->rdata_table_len;
	p = rd->rdata_table + index * RPC_PACKET_SIZE;
	rd->rdata_table_idx = index + 1;
	return p;
}

/* Completes an EE request in the SIF interrupt handler. */
void _request_end(void *packet, void *data)
{
	sceSifRpcPkt *pkt = packet;
	sceSifClientData *client;
	sceSifRpcData *rpcd;

	switch (pkt->u.rend.cid) {
	case SIF_CMDC_RPC_CALL:
		client = pkt->client;
		if (client->func) {
			client->func(client->para);
		}
		break;
	case SIF_CMDC_RPC_BIND:
		client = pkt->client;
		client->serve = pkt->u.rend.server;
		client->buff = pkt->u.rend.buff;
		client->cbuff = pkt->u.rend.cbuff;
		break;
	case SIF_CMDC_RPC_RDATA:
		break;
	}
	rpcd = &pkt->client->rpcd;
	if (rpcd->tid >= 0) {
		iSignalSema(rpcd->tid);
	}
	_sceRpcFreePacket(rpcd->paddr);
	rpcd->paddr = 0;
}

/* Sends the requested EE data ahead of the completion packet. */
void _request_rdata(void *packet, void *data)
{
	sceSifRpcPkt *pkt = packet;
	sceSifRpcPkt *rpkt;

	rpkt = _sceRpcGetFPacket(data);
	rpkt->pkt_addr = pkt->pkt_addr;
	rpkt->client = pkt->client;
	rpkt->u.rend.cid = SIF_CMDC_RPC_RDATA;
	isceSifSendCmd(SIF_CMDC_RPC_END, rpkt, RPC_PACKET_SIZE, pkt->u.rdata.src, pkt->u.rdata.dest, pkt->u.rdata.size);
}

/* Searches the registered servers on every queue, including idle servers. */
static sceSifServeData *_search_svdata(u_int command, struct rpc_data *rd)
{
	sceSifQueueData *qd;
	sceSifServeData *sd;

	for (qd = rd->active_queue; qd; qd = qd->next) {
		for (sd = qd->link; sd; sd = sd->link) {
			if (sd->command == command) {
				return sd;
			}
		}
	}
	return 0;
}

/* Replies with a null server if the IOP needs to retry the bind. */
void _request_bind(void *packet, void *data)
{
	sceSifRpcPkt *pkt = packet;
	sceSifRpcPkt *rend;
	sceSifServeData *sd;

	rend = _sceRpcGetFPacket(data);
	rend->pkt_addr = pkt->pkt_addr;
	rend->client = pkt->client;
	rend->u.rend.cid = SIF_CMDC_RPC_BIND;
	sd = _search_svdata(pkt->u.bind.sid, data);
	if (!sd) {
		rend->u.rend.server = 0;
		rend->u.rend.buff = 0;
		rend->u.rend.cbuff = 0;
	} else {
		rend->u.rend.server = sd;
		rend->u.rend.buff = sd->buff;
		rend->u.rend.cbuff = sd->cbuff;
	}
	isceSifSendCmd(SIF_CMDC_RPC_END, rend, RPC_PACKET_SIZE, 0, 0, 0);
}

/* Can succeed with no server. Check bd->serve after completion. */
int sceSifBindRpc(sceSifClientData *bd, u_int request, u_int mode)
{
	sceSifRpcPkt *pkt;
	struct SemaParam sema;

	bd->command = 0;
	bd->serve = 0;
	pkt = _sceRpcGetPacket(&sif_rpc_data);
	if (!pkt) {
		return -SIF_RPCE_GETP;
	}
	bd->rpcd.paddr = pkt;
	bd->rpcd.pid = pkt->rpc_id;
	pkt->u.bind.sid = request;
	pkt->pkt_addr = pkt; /* redundant as written */
	pkt->client = bd;

	if (!(mode & SIF_RPCM_NOWAIT)) {
		sema.initCount = 0;
		sema.maxCount = 1;
		bd->rpcd.tid = CreateSema(&sema);
		if (bd->rpcd.tid < 0) {
			return -SIF_RPCE_CSEMA; /* NOTE: bug: the packet is not freed */
		}
		if (!sceSifSendCmd(SIF_CMDC_RPC_BIND, pkt, RPC_PACKET_SIZE, 0, 0, 0)) {
			return -SIF_RPCE_SENDP; /* NOTE: bug: neither the packet nor the semaphore is freed */
		}
		WaitSema(bd->rpcd.tid);
		DeleteSema(bd->rpcd.tid);
	} else {
		bd->rpcd.tid = -1;
		if (!sceSifSendCmd(SIF_CMDC_RPC_BIND, pkt, RPC_PACKET_SIZE, 0, 0, 0)) {
			return -SIF_RPCE_SENDP; /* NOTE: bug: the packet is not freed */
		}
	}
	return 0;
}

/* Queues the call on the server itself. Each server can hold only one pending call. */
void _request_call(void *packet, void *data)
{
	sceSifRpcPkt *pkt = packet;
	sceSifServeData *sd = pkt->u.call.server;
	sceSifQueueData *qd = sd->base;

	if (qd->start == 0) {
		qd->start = sd;
		qd->end = sd;
	} else {
		qd->end->link = sd; /* NOTE: bug: link also chains the servers of the queue */
		qd->end = sd;
	}
	sd->paddr = pkt->pkt_addr;
	sd->client = pkt->client;
	sd->fno = pkt->u.call.fno;
	sd->size = pkt->u.call.ssize;
	sd->receive = pkt->u.call.receive;
	sd->rsize = pkt->u.call.rsize;
	sd->rmode = pkt->u.call.rmode;
	sd->rid = pkt->rec_id;
	if (qd->key >= 0 && qd->active == 0) {
		_iWakeupThread(qd->key);
	}
}

/* Requests an RPC_END interrupt for a waiter or callback, a DMA reply for polling. */
int sceSifCallRpc(sceSifClientData *bd, u_int fno, u_int mode, void *send, int ssize, void *receive, int rsize,
    sceSifEndFunc end_function, void *end_param)
{
	sceSifRpcPkt *pkt;
	struct SemaParam sema;

	pkt = _sceRpcGetPacket(&sif_rpc_data);
	if (!pkt) {
		return -SIF_RPCE_GETP;
	}
	bd->rpcd.paddr = pkt;
	bd->rpcd.pid = pkt->rpc_id;
	bd->func = end_function;
	bd->para = end_param;
	pkt->pkt_addr = pkt; /* redundant as written */
	pkt->client = bd;
	pkt->u.call.fno = fno;
	pkt->u.call.ssize = ssize;
	pkt->u.call.receive = receive;
	pkt->u.call.rsize = rsize;
	pkt->u.call.server = bd->serve;

	if (!(mode & SIF_RPCM_NOWBDC)) {
		if (ssize > 0) {
			sceSifWriteBackDCache(send, ssize);
		}
		if (rsize > 0 && send != receive) {
			sceSifWriteBackDCache(receive, rsize);
		}
	}

	if (mode & SIF_RPCM_NOWAIT) {
		if (!end_function) {
			pkt->u.call.rmode = RPC_REPLY_DMA;
		} else {
			pkt->u.call.rmode = RPC_REPLY_CMD;
		}
		bd->rpcd.tid = -1;
		if (!sceSifSendCmd(SIF_CMDC_RPC_CALL, pkt, RPC_PACKET_SIZE, send, bd->buff, ssize)) {
			return -SIF_RPCE_SENDP; /* NOTE: bug: the packet is not freed */
		}
	} else {
		sema.initCount = 0;
		sema.maxCount = 1;
		bd->rpcd.tid = CreateSema(&sema);
		if (bd->rpcd.tid < 0) {
			return -SIF_RPCE_CSEMA; /* NOTE: bug: the packet is not freed */
		}
		pkt->u.call.rmode = RPC_REPLY_CMD;
		if (!sceSifSendCmd(SIF_CMDC_RPC_CALL, pkt, RPC_PACKET_SIZE, send, bd->buff, ssize)) {
			return -SIF_RPCE_SENDP; /* NOTE: bug: neither the packet nor the semaphore is freed */
		}
		WaitSema(bd->rpcd.tid);
		DeleteSema(bd->rpcd.tid);
	}
	return 0;
}
