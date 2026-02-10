#include <linux/dma-mapping.h>
#include <linux/errno.h>
#include <linux/fb.h>
#include <linux/kernel.h>
#include <linux/kthread.h>
#include <linux/ipu-v3.h>
#include <linux/signal.h>
#include <linux/delay.h>
#include "interlocked.h"
#include <linux/mman.h>
#include "CommunicateFB.h"
#include "mxcfb_info.h"

#define INVALID_PHYSICAL_ADDRESS   0
#define CHECK_TIME_PERIOD          100
#define TIMEOUT_BEFORE_RETRANSMIT  5
#define DEFAULT_SCALER_FOR_GRAPHICS_MODE       6
#define DEFAULT_SCALER_FOR_DATA_MODE           3

#define CHECK_PARAMETERS(condition) \
	if(!(condition)) return;

#define CHECK_PARAMETERS_AND_RETURN(condition, value) \
	if (!(condition)) return value


#define RGB(r, g, b) ((r << 18) | (g << 10) | b<<2)

uint32_t adwMapFromVideoMode[] = {RGB(0, 0, 0), RGB(0, 0, 2), RGB(0, 1, 2), RGB(0, 2, 2), RGB(0, 3, 2), RGB(2, 0, 2)};

int IPUScheduleFunc(void* pvParam);
int IPUIdleFunc(void* pvParam);

void 
InitializeCommunicationChannel(PCommunicationChannel pccCommunicationChannel, uint8_t bChannelId, uint32_t nBuffers)
{
    uint32_t i;

	if (nBuffers > MAX_NUM_OF_BUFFERS)
		nBuffers = MAX_NUM_OF_BUFFERS;
	sema_init(&pccCommunicationChannel->m_sForBuffers, nBuffers);
	mutex_init(&pccCommunicationChannel->m_mLock);
	pccCommunicationChannel->m_dwDefaultBPP = 0;
	pccCommunicationChannel->m_cbSizePerPartition = 0; 
	pccCommunicationChannel->m_cbRealSizePerFrame = 0;
	pccCommunicationChannel->m_nBuffers = nBuffers;
	pccCommunicationChannel->m_dmaaPhyBase = INVALID_PHYSICAL_ADDRESS;
	pccCommunicationChannel->m_pvInKernelAddress = NULL;
	pccCommunicationChannel->m_dwOffsetForPageAlign = 0;
	pccCommunicationChannel->m_dwInUserAddress = 0;
    pccCommunicationChannel->m_bChannelId = bChannelId;
	pccCommunicationChannel->m_bPriority = 0;
	pccCommunicationChannel->m_bReliable = false;
	pccCommunicationChannel->m_bCurPartitionInUse = 0;
	for (i=0; i<nBuffers; i++)
	{
		pccCommunicationChannel->m_acbnBufferNode[i].m_lhEntryForQueue.next = pccCommunicationChannel->m_acbnBufferNode[i].m_lhEntryForQueue.prev = NULL;
		pccCommunicationChannel->m_acbnBufferNode[i].m_pccCommunicationChannel = pccCommunicationChannel;
		pccCommunicationChannel->m_acbnBufferNode[i].m_uBufferIndex = i;
		pccCommunicationChannel->m_acbnBufferNode[i].m_uTransmissionId = 0;
		pccCommunicationChannel->m_acbnBufferNode[i].m_uTransmissionState = TRANSMISSION_STATE_IDLE;
		pccCommunicationChannel->m_acbnBufferNode[i].m_dwTimeoutForRetransmit = 0;
	}
	for (; i<MAX_NUM_OF_BUFFERS; i++)
	{ 
	    pccCommunicationChannel->m_acbnBufferNode[i].m_lhEntryForQueue.next = pccCommunicationChannel->m_acbnBufferNode[i].m_lhEntryForQueue.prev = NULL;
		pccCommunicationChannel->m_acbnBufferNode[i].m_pccCommunicationChannel = NULL;
		pccCommunicationChannel->m_acbnBufferNode[i].m_uBufferIndex = 0;
		pccCommunicationChannel->m_acbnBufferNode[i].m_uTransmissionId = 0;
		pccCommunicationChannel->m_acbnBufferNode[i].m_uTransmissionState = TRANSMISSION_STATE_IDLE;
		pccCommunicationChannel->m_acbnBufferNode[i].m_dwTimeoutForRetransmit = 0;
	}
	pccCommunicationChannel->m_lhFreeNodeEntry.next = pccCommunicationChannel->m_lhFreeNodeEntry.prev = NULL;
	pccCommunicationChannel->m_bVMIsAllocatedByUser = false;
	pccCommunicationChannel->m_bInClosing = false;
}

void 
DeinitializeCommunicationChannel(PCommunicationChannel pccCommunicationChannel)
{
    uint32_t i;
	// Check if the channel is freed
	CHECK_PARAMETERS(!pccCommunicationChannel->m_pvInKernelAddress && (pccCommunicationChannel->m_dmaaPhyBase == INVALID_PHYSICAL_ADDRESS));

	pccCommunicationChannel->m_bVMIsAllocatedByUser = false;
	pccCommunicationChannel->m_lhFreeNodeEntry.next = pccCommunicationChannel->m_lhFreeNodeEntry.prev = NULL;
	
	for (i=0; i<MAX_NUM_OF_BUFFERS; i++)
	{
		pccCommunicationChannel->m_acbnBufferNode[i].m_lhEntryForQueue.next = pccCommunicationChannel->m_acbnBufferNode[i].m_lhEntryForQueue.prev = NULL;
		pccCommunicationChannel->m_acbnBufferNode[i].m_pccCommunicationChannel = NULL;
		pccCommunicationChannel->m_acbnBufferNode[i].m_uBufferIndex = 0;
		pccCommunicationChannel->m_acbnBufferNode[i].m_uTransmissionId = 0;
		pccCommunicationChannel->m_acbnBufferNode[i].m_uTransmissionState = TRANSMISSION_STATE_IDLE;
		pccCommunicationChannel->m_acbnBufferNode[i].m_dwTimeoutForRetransmit = 0;
	}
	pccCommunicationChannel->m_bCurPartitionInUse = 0;
	pccCommunicationChannel->m_bReliable = false;
	pccCommunicationChannel->m_bPriority = 0;
	pccCommunicationChannel->m_bChannelId = 0;
	pccCommunicationChannel->m_dwInUserAddress = 0;
	pccCommunicationChannel->m_dwOffsetForPageAlign = 0;
	pccCommunicationChannel->m_pvInKernelAddress = NULL;
	pccCommunicationChannel->m_dmaaPhyBase = INVALID_PHYSICAL_ADDRESS;
	pccCommunicationChannel->m_nBuffers = 0;
	pccCommunicationChannel->m_cbSizePerPartition = 0;
	pccCommunicationChannel->m_cbRealSizePerFrame = 0;
	pccCommunicationChannel->m_dwDefaultBPP = 0;
	mutex_destroy(&pccCommunicationChannel->m_mLock);
}

bool 
AllocateCommunicationBuffer(PCommunicationChannel pccCommunicationChannel, struct device* pdDevice, uint32_t dwDefaultBPP, uint32_t dwLength)
{
	uint32_t dwSizePerPixel;
	uint32_t dwRoundSize;
    void* pvAddr;
	
	CHECK_PARAMETERS_AND_RETURN(pccCommunicationChannel && pdDevice && (pccCommunicationChannel->m_dmaaPhyBase == INVALID_PHYSICAL_ADDRESS), false);
	
	switch (dwDefaultBPP)
	{
		case 16 :
			dwSizePerPixel = 2;
			break;
		case 18 :
		case 24 :
		case 32 :
			dwSizePerPixel = 4;
			break;
		default:
			return false;  // invalid parameter
	}
	dwRoundSize = (dwSizePerPixel*dwLength+PAGE_SIZE-1)/PAGE_SIZE*PAGE_SIZE; /* force page align to provide the protection */
	pccCommunicationChannel->m_pvInKernelAddress = dma_alloc_writecombine(pdDevice, dwRoundSize*pccCommunicationChannel->m_nBuffers+PAGE_SIZE, &pccCommunicationChannel->m_dmaaPhyBase, GFP_DMA | GFP_KERNEL);
	if (!pccCommunicationChannel->m_pvInKernelAddress)
	{	
		pccCommunicationChannel->m_dmaaPhyBase = INVALID_PHYSICAL_ADDRESS;
		return false;
	}
	pvAddr = (void*)((((uint32_t)pccCommunicationChannel->m_pvInKernelAddress)+PAGE_SIZE-1)/PAGE_SIZE*PAGE_SIZE);
	pccCommunicationChannel->m_dwOffsetForPageAlign = (uint8_t*)pvAddr - (uint8_t*)pccCommunicationChannel->m_pvInKernelAddress;
	pccCommunicationChannel->m_pvInKernelAddress = pvAddr; /* align to page boundary */
	pccCommunicationChannel->m_dmaaPhyBase += pccCommunicationChannel->m_dwOffsetForPageAlign;
	pccCommunicationChannel->m_dwDefaultBPP = dwDefaultBPP;
	pccCommunicationChannel->m_cbSizePerPartition = dwRoundSize;
	pccCommunicationChannel->m_cbRealSizePerFrame = dwSizePerPixel*dwLength;
	pccCommunicationChannel->m_nBuffers = pccCommunicationChannel->m_nBuffers;
	pccCommunicationChannel->m_bCurPartitionInUse = 0;
	return true;
}

void 
FreeCommunicationBuffer(PCommunicationChannel pccCommunicationChannel, struct device* pdDevice)
{
	uint32_t i;
	CHECK_PARAMETERS(pccCommunicationChannel && pdDevice && (pccCommunicationChannel->m_dmaaPhyBase != INVALID_PHYSICAL_ADDRESS) &&
		             (pccCommunicationChannel->m_dwInUserAddress == 0));
	/* before freeing communication buffer, make sure that none of the partition is in the transmission queue */
	for (i=0; i<pccCommunicationChannel->m_nBuffers; i++)
	{
	  CHECK_PARAMETERS(!pccCommunicationChannel->m_acbnBufferNode[i].m_lhEntryForQueue.next && !pccCommunicationChannel->m_acbnBufferNode[i].m_lhEntryForQueue.prev);  
	}
	pccCommunicationChannel->m_pvInKernelAddress = ((uint8_t*)(pccCommunicationChannel->m_pvInKernelAddress)) - pccCommunicationChannel->m_dwOffsetForPageAlign;
	pccCommunicationChannel->m_dmaaPhyBase -= pccCommunicationChannel->m_dwOffsetForPageAlign;
	dma_free_writecombine(pdDevice, pccCommunicationChannel->m_cbSizePerPartition*pccCommunicationChannel->m_nBuffers+PAGE_SIZE, 
						  pccCommunicationChannel->m_pvInKernelAddress, pccCommunicationChannel->m_dmaaPhyBase);
	pccCommunicationChannel->m_dwDefaultBPP = 0;
	pccCommunicationChannel->m_cbSizePerPartition = 0;
	pccCommunicationChannel->m_cbRealSizePerFrame = 0;
	pccCommunicationChannel->m_nBuffers = 0;
	pccCommunicationChannel->m_bCurPartitionInUse = 0;
    pccCommunicationChannel->m_dwOffsetForPageAlign = 0;
	pccCommunicationChannel->m_pvInKernelAddress = NULL;
	pccCommunicationChannel->m_dmaaPhyBase = INVALID_PHYSICAL_ADDRESS;
}

bool 
InitializeCommunicationPriorityQueue(PCommunicationPriorityQueue pCommunicationPriorityQueue)
{
    uint32_t i;

	CHECK_PARAMETERS_AND_RETURN(pCommunicationPriorityQueue, false);
	
	pCommunicationPriorityQueue->m_dwNeedSchedule = 0;
	pCommunicationPriorityQueue->m_dwPriorityMask = 0;
	for (i=0; i<MAXIMUM_COMMUNICATION_PRIORITY; i++)
	{
		INIT_LIST_HEAD(pCommunicationPriorityQueue->m_alhPriorityQueue + i);
	}
	INIT_LIST_HEAD(&pCommunicationPriorityQueue->m_lhPendingForReply);
	init_waitqueue_head(&pCommunicationPriorityQueue->m_wqhEventForPendingList);
	pCommunicationPriorityQueue->m_nItemsInPendingList = 0;
	spin_lock_init(&pCommunicationPriorityQueue->m_slLockForQueue);
	return true;
}

void 
DeinitializeCommunicationPriorityQueue(PCommunicationPriorityQueue pCommunicationPriorityQueue)
{
	CHECK_PARAMETERS(pCommunicationPriorityQueue && !pCommunicationPriorityQueue->m_dwPriorityMask);
	
	pCommunicationPriorityQueue->m_nItemsInPendingList = 0;
	pCommunicationPriorityQueue->m_dwNeedSchedule = 0;
}

int 
AddCommunicationChannelToTransmitEx(PCommunicationPriorityQueue pCommunicationPriorityQueue, PCommunicationChannel pccCommunicationChannel, void* pvAddress, uint32_t cbSize)
{
    int iBufIndex;
	uint32_t dwPriority;
	bool bPreviousEmpty;
	PCommunicationManager pcm = (PCommunicationManager)container_of(pCommunicationPriorityQueue, CCommunicationManager, m_cpqPriorityQueue);
		
	CHECK_PARAMETERS_AND_RETURN(pCommunicationPriorityQueue && pccCommunicationChannel, -1);
	if (pccCommunicationChannel->m_bInClosing)
		return -1;
	
	dwPriority = pccCommunicationChannel->m_bPriority;
	CHECK_PARAMETERS_AND_RETURN(dwPriority < MAXIMUM_COMMUNICATION_PRIORITY, -1);

	mutex_lock(&pccCommunicationChannel->m_mLock);
	iBufIndex = pccCommunicationChannel->m_bCurPartitionInUse;
	if (iBufIndex >= pccCommunicationChannel->m_nBuffers)
	{
		iBufIndex = -1;
		goto End;
	}
	if (pvAddress &&
		((uint32_t)pvAddress != pccCommunicationChannel->m_dwInUserAddress + pccCommunicationChannel->m_cbSizePerPartition*iBufIndex))
	{
		iBufIndex = -1;
		goto End;
	}
	if (!cbSize)
		cbSize = pccCommunicationChannel->m_cbRealSizePerFrame;
	else
	{	
		cbSize += 4; // meta data
		if (cbSize > pccCommunicationChannel->m_cbRealSizePerFrame)
			cbSize = pccCommunicationChannel->m_cbRealSizePerFrame;
	}
	SetMetaDataForCommunicationChannel(pcm, &pccCommunicationChannel->m_acbnBufferNode[iBufIndex], cbSize); // time consuming operation
	spin_lock(&pCommunicationPriorityQueue->m_slLockForQueue);
	if (pccCommunicationChannel->m_acbnBufferNode[iBufIndex].m_lhEntryForQueue.next || pccCommunicationChannel->m_acbnBufferNode[iBufIndex].m_lhEntryForQueue.prev)
    	iBufIndex = -1;
	else
	{ 
		bPreviousEmpty = !pCommunicationPriorityQueue->m_dwPriorityMask;
		list_add_tail(&pccCommunicationChannel->m_acbnBufferNode[iBufIndex].m_lhEntryForQueue, &pCommunicationPriorityQueue->m_alhPriorityQueue[dwPriority]);
		pCommunicationPriorityQueue->m_dwPriorityMask |= (1 << (31-dwPriority));
		pccCommunicationChannel->m_acbnBufferNode[iBufIndex].m_uTransmissionState = TRANSMISSION_STATE_WAIT_TRANSMIT;
	}
	spin_unlock(&pCommunicationPriorityQueue->m_slLockForQueue);
	if (iBufIndex != -1)
	{
		if (++iBufIndex == pccCommunicationChannel->m_nBuffers)
			iBufIndex = 0;
		pccCommunicationChannel->m_bCurPartitionInUse = iBufIndex;
	}
End:
	mutex_unlock(&pccCommunicationChannel->m_mLock);
	if (iBufIndex == -1)
		return iBufIndex;
	if (bPreviousEmpty)
		pCommunicationPriorityQueue->m_dwNeedSchedule = 1;
	/* make sure at least for free buffer is available when return */
    down(&pccCommunicationChannel->m_sForBuffers);
	if (pccCommunicationChannel->m_bInClosing)
		return -1;
	return iBufIndex;
}


PCommunicationBufferNode
RemoveHighestPriorityCommunicationChannel(PCommunicationPriorityQueue pCommunicationPriorityQueue)
{  
	// this function can be called in atiom environment.
	PCommunicationBufferNode pcbnCommuBufferNode = NULL;
	struct list_head * plhEntry;
	uint32_t dwHighestPriority;
	bool bEmptyAfter;

	CHECK_PARAMETERS_AND_RETURN(pCommunicationPriorityQueue, pcbnCommuBufferNode);
	
	if (!pCommunicationPriorityQueue->m_dwPriorityMask)
		return pcbnCommuBufferNode;
	spin_lock(&pCommunicationPriorityQueue->m_slLockForQueue);
	/*get the highest priority using assembly language
	*/
	asm("CLZ %[result], %[value]"
		: [result]"=r" (dwHighestPriority)
		: [value]"r"   (pCommunicationPriorityQueue->m_dwPriorityMask)
		:
	   );
	plhEntry = pCommunicationPriorityQueue->m_alhPriorityQueue[dwHighestPriority].next;
	__list_del_entry(plhEntry);
	if (list_empty(&pCommunicationPriorityQueue->m_alhPriorityQueue[dwHighestPriority]))
		pCommunicationPriorityQueue->m_dwPriorityMask &= ~(1<<(31-dwHighestPriority));
	bEmptyAfter = !pCommunicationPriorityQueue->m_dwPriorityMask;
    plhEntry->next = plhEntry->prev = NULL;
	pcbnCommuBufferNode = container_of(plhEntry, CCommunicationBufferNode, m_lhEntryForQueue);
	pcbnCommuBufferNode->m_uTransmissionState = TRANSMISSION_STATE_IN_TRANSMIT;
	pcbnCommuBufferNode->m_lhEntryForQueue.next = pcbnCommuBufferNode->m_lhEntryForQueue.prev = NULL;
	spin_unlock(&pCommunicationPriorityQueue->m_slLockForQueue);
	if (!bEmptyAfter)
		pCommunicationPriorityQueue->m_dwNeedSchedule = 1;
	return pcbnCommuBufferNode;
}

void 
AddCommunicationChannelToPendingQueue(PCommunicationPriorityQueue pCommunicationPriorityQueue, 
													   PCommunicationBufferNode pcbnCommuBufferNode, uint32_t dwCureTimeStamp)
{
	CHECK_PARAMETERS(pCommunicationPriorityQueue && pcbnCommuBufferNode);
	
	pcbnCommuBufferNode->m_dwTimeoutForRetransmit = dwCureTimeStamp + TIMEOUT_BEFORE_RETRANSMIT;
	spin_lock(&pCommunicationPriorityQueue->m_slLockForQueue);
	list_add_tail(&pcbnCommuBufferNode->m_lhEntryForQueue, &pCommunicationPriorityQueue->m_lhPendingForReply);
	pCommunicationPriorityQueue->m_nItemsInPendingList++;
	pcbnCommuBufferNode->m_uTransmissionState = TRANSMISSION_STATE_WAIT_RESPONSE;
	wake_up(&pCommunicationPriorityQueue->m_wqhEventForPendingList);
	spin_unlock(&pCommunicationPriorityQueue->m_slLockForQueue);
}

bool 
CheckPendingQueueTimeout(PCommunicationPriorityQueue pCommunicationPriorityQueue, uint32_t dwCurTimeStamp)
{
    bool bResult = false;
	PCommunicationBufferNode pcbnCommuBufferNode = NULL;
	bool bPreviousEmpty = false;
	struct list_head * plhEntry;
	
	spin_lock(&pCommunicationPriorityQueue->m_slLockForQueue);
	if (!list_empty(&pCommunicationPriorityQueue->m_lhPendingForReply))
	{
		plhEntry = pCommunicationPriorityQueue->m_lhPendingForReply.next;
		pcbnCommuBufferNode = container_of(plhEntry, CCommunicationBufferNode, m_lhEntryForQueue);
		if ((dwCurTimeStamp >= pcbnCommuBufferNode->m_dwTimeoutForRetransmit) && 
			  (dwCurTimeStamp - pcbnCommuBufferNode->m_dwTimeoutForRetransmit < UINT_MAX/2))
		{
			__list_del_entry(plhEntry);
			--pCommunicationPriorityQueue->m_nItemsInPendingList;
			pcbnCommuBufferNode->m_dwTimeoutForRetransmit = 0;
			bPreviousEmpty = !pCommunicationPriorityQueue->m_dwPriorityMask;
	        list_add(&pcbnCommuBufferNode->m_lhEntryForQueue, &pCommunicationPriorityQueue->m_alhPriorityQueue[0]);
	        pCommunicationPriorityQueue->m_dwPriorityMask |= (1 << 31);
	        pcbnCommuBufferNode->m_uTransmissionState = TRANSMISSION_STATE_WAIT_RETRANSMIT;
			bResult = true;
		}
	}
	spin_unlock(&pCommunicationPriorityQueue->m_slLockForQueue);
	if (bPreviousEmpty)
		pCommunicationPriorityQueue->m_dwNeedSchedule = 1;
	
	return bResult;
}

bool 
OnHandleChannelTransmitFinished(PCommunicationPriorityQueue pCommunicationPriorityQueue, uint32_t dwTransmitId)
{
	bool bResult = false;
	bool bContinue = true;
	CHECK_PARAMETERS_AND_RETURN(pCommunicationPriorityQueue, bResult);

	while (bContinue)
	{
		PCommunicationBufferNode pcbnCommuBufferNode = NULL;
		struct list_head * plhEntry;
		spin_lock(&pCommunicationPriorityQueue->m_slLockForQueue);
        plhEntry = pCommunicationPriorityQueue->m_lhPendingForReply.next;
		pcbnCommuBufferNode = container_of(plhEntry, CCommunicationBufferNode, m_lhEntryForQueue);
		if ((pcbnCommuBufferNode->m_uTransmissionId <= dwTransmitId) &&
			(dwTransmitId - pcbnCommuBufferNode->m_uTransmissionId < UINT_MAX/2))
		{
			__list_del_entry(plhEntry);
			--pCommunicationPriorityQueue->m_nItemsInPendingList;
			pcbnCommuBufferNode->m_lhEntryForQueue.next = pcbnCommuBufferNode->m_lhEntryForQueue.prev = NULL;
			pcbnCommuBufferNode->m_uTransmissionState = TRANSMISSION_STATE_IDLE;
			bResult = true;
		}
		else
		{
		  	bContinue = false;
		}
		spin_unlock(&pCommunicationPriorityQueue->m_slLockForQueue);
	}
	return bResult;
}

void 
CancelChannelTransmission(PCommunicationPriorityQueue pCommunicationPriorityQueue, PCommunicationChannel pccCommunicationChannel)
{

	uint32_t i = 0;
	uint32_t dwCur;
	
  	CHECK_PARAMETERS(pCommunicationPriorityQueue && pccCommunicationChannel);
	
    spin_lock(&pCommunicationPriorityQueue->m_slLockForQueue);
	if (pccCommunicationChannel->m_bCurPartitionInUse == pccCommunicationChannel->m_nBuffers-1)
		dwCur = 0;
	else
		dwCur = pccCommunicationChannel->m_bCurPartitionInUse+1;
	spin_unlock(&pCommunicationPriorityQueue->m_slLockForQueue);
	
	for (i=0; i<pccCommunicationChannel->m_nBuffers; i++)
	{
		spin_lock(&pCommunicationPriorityQueue->m_slLockForQueue);
        switch (pccCommunicationChannel->m_acbnBufferNode[dwCur].m_uTransmissionState)
        {
        	case TRANSMISSION_STATE_IDLE :
				break;
			case TRANSMISSION_STATE_WAIT_TRANSMIT :
				{
					uint32_t dwPriority = pccCommunicationChannel->m_bPriority;
					__list_del_entry(&pccCommunicationChannel->m_acbnBufferNode[dwCur].m_lhEntryForQueue);
					if (list_empty(&pCommunicationPriorityQueue->m_alhPriorityQueue[dwPriority]))
		              pCommunicationPriorityQueue->m_dwPriorityMask &= ~(1<<(31-dwPriority));
					pccCommunicationChannel->m_acbnBufferNode[dwCur].m_lhEntryForQueue.next = pccCommunicationChannel->m_acbnBufferNode[dwCur].m_lhEntryForQueue.prev = NULL;
					pccCommunicationChannel->m_acbnBufferNode[dwCur].m_uTransmissionState = TRANSMISSION_STATE_IDLE;
                    up(&pccCommunicationChannel->m_sForBuffers);
				}
				break;
			case TRANSMISSION_STATE_WAIT_RETRANSMIT :
				{
					__list_del_entry(&pccCommunicationChannel->m_acbnBufferNode[dwCur].m_lhEntryForQueue);
					if (list_empty(&pCommunicationPriorityQueue->m_alhPriorityQueue[0]))
		              pCommunicationPriorityQueue->m_dwPriorityMask &= ~(1<<(31-0));
					pccCommunicationChannel->m_acbnBufferNode[dwCur].m_lhEntryForQueue.next = pccCommunicationChannel->m_acbnBufferNode[dwCur].m_lhEntryForQueue.prev = NULL;
					pccCommunicationChannel->m_acbnBufferNode[dwCur].m_uTransmissionState = TRANSMISSION_STATE_IDLE;
					up(&pccCommunicationChannel->m_sForBuffers);
				}
				break;
			case TRANSMISSION_STATE_WAIT_RESPONSE :
			   	{
					__list_del_entry(&pccCommunicationChannel->m_acbnBufferNode[dwCur].m_lhEntryForQueue);
					--pCommunicationPriorityQueue->m_nItemsInPendingList;
					pccCommunicationChannel->m_acbnBufferNode[dwCur].m_lhEntryForQueue.next = pccCommunicationChannel->m_acbnBufferNode[dwCur].m_lhEntryForQueue.prev = NULL;
					pccCommunicationChannel->m_acbnBufferNode[dwCur].m_uTransmissionState = TRANSMISSION_STATE_IDLE;
					up(&pccCommunicationChannel->m_sForBuffers);
				}
				break;
        	}
		spin_unlock(&pCommunicationPriorityQueue->m_slLockForQueue);
		if (pccCommunicationChannel->m_acbnBufferNode[dwCur].m_uTransmissionState == TRANSMISSION_STATE_IN_TRANSMIT)
		{
			/* no way to cancel but wait */
			while (pccCommunicationChannel->m_acbnBufferNode[dwCur].m_uTransmissionState == TRANSMISSION_STATE_IN_TRANSMIT)
				msleep(16);
		}
		else 
		{	
			/* check the next one */
			if (++dwCur == pccCommunicationChannel->m_nBuffers)
				dwCur = 0;
		}
	}
	
}

void 
InitializeIPUCommandBuffer(PIPUCommandBuffer pipucbCommandBuffer)
{
	pipucbCommandBuffer->m_dwNeedSchedule = 0;
	pipucbCommandBuffer->m_dwCommandId = 0;
	memset(pipucbCommandBuffer->m_aipucfbiFrameBufferInfo, sizeof(pipucbCommandBuffer->m_aipucfbiFrameBufferInfo), 0);
	init_completion(&pipucbCommandBuffer->m_cCommandArriving);
	init_completion(&pipucbCommandBuffer->m_cCommandCompleted);
}

void 
DeinitializeIPUCommandBuffer(PIPUCommandBuffer pipucbCommandBuffer)
{
	memset(pipucbCommandBuffer->m_aipucfbiFrameBufferInfo, sizeof(pipucbCommandBuffer->m_aipucfbiFrameBufferInfo), 0);
	pipucbCommandBuffer->m_dwCommandId = 0;
	pipucbCommandBuffer->m_dwNeedSchedule = 0;
}

void
InitializeScheduleInfo(PScheduleInfo psiScheduleInfo)
{
	psiScheduleInfo->m_dwScheduleReason = 0;
	psiScheduleInfo->m_dwWaitForVSync = 0;
	psiScheduleInfo->m_dwDelaySchedule = 0;
	psiScheduleInfo->m_dwScalerForCommunicationChannel = 3;
	InitializeIPUCommandBuffer(&psiScheduleInfo->m_ipucbCommandBuffer);
	psiScheduleInfo->m_dmaaBGCur = 0;
	psiScheduleInfo->m_sBGSize.m_cx = psiScheduleInfo->m_sBGSize.m_cy = 0;
	psiScheduleInfo->m_dwStride = 0;
	psiScheduleInfo->m_pOffset.m_x = psiScheduleInfo->m_pOffset.m_y = 0;
	psiScheduleInfo->m_bIsOverlayEnabled = false;
	psiScheduleInfo->m_dwGlobalAlphaFlags = 0;
	psiScheduleInfo->m_iAlphaValue = 0;
	psiScheduleInfo->m_dwColorKeyFlags = 0;
	psiScheduleInfo->m_dwColorKey = 0;
	psiScheduleInfo->m_dwSavedMetaData = 0;
	psiScheduleInfo->m_pcbnChannelBufferBeingTransmitted = NULL;
}

void 
DeinitializeScheduleInfo(PScheduleInfo psiScheduleInfo)
{
	psiScheduleInfo->m_pcbnChannelBufferBeingTransmitted = NULL;
	psiScheduleInfo->m_dwSavedMetaData = 0;
	psiScheduleInfo->m_dwColorKey = 0;
	psiScheduleInfo->m_dwColorKeyFlags = 0;
	psiScheduleInfo->m_iAlphaValue = 0;
	psiScheduleInfo->m_dwGlobalAlphaFlags = 0;
	psiScheduleInfo->m_bIsOverlayEnabled = false;
	psiScheduleInfo->m_pOffset.m_x = psiScheduleInfo->m_pOffset.m_y = 0;
	psiScheduleInfo->m_dwStride = 0;
	psiScheduleInfo->m_sBGSize.m_cx = psiScheduleInfo->m_sBGSize.m_cy = 0;
	psiScheduleInfo->m_dmaaBGCur = 0;
	DeinitializeIPUCommandBuffer(&psiScheduleInfo->m_ipucbCommandBuffer);
	psiScheduleInfo->m_dwScalerForCommunicationChannel = 0;
	psiScheduleInfo->m_dwDelaySchedule = 0;
	psiScheduleInfo->m_dwWaitForVSync = 0;
	psiScheduleInfo->m_dwScheduleReason = 0;
}

bool 
InitializeCommunicationManager(PCommunicationManager pcmCommunicationManager, struct fb_info* pfbiFrameBuffer)
{
    uint32_t i;
    static const struct sched_param spParam = { .sched_priority = 2 /*sched_get_priority_max(SCHED_RR)*/ };
	uint8_t* pbConfigurations = NULL;
	
	CHECK_PARAMETERS_AND_RETURN(pcmCommunicationManager && pfbiFrameBuffer, false);
	pcmCommunicationManager->m_pfbiBGFrameBuffer = pfbiFrameBuffer;
	pcmCommunicationManager->m_dwXRes = 0;
	pcmCommunicationManager->m_dwYRes = 0;
	pcmCommunicationManager->m_dwBPP = 0;
	if (!GetCommunicationManagerOfProperty(pcmCommunicationManager, &pbConfigurations))
		return false;
	pcmCommunicationManager->m_pccCommunicationChannel = (PCommunicationChannel)kmalloc(pcmCommunicationManager->m_dwMaximumCommunicationChannels*sizeof(CCommunicationChannel), GFP_KERNEL);
	if (!pcmCommunicationManager->m_pccCommunicationChannel)
	{
		kfree(pbConfigurations);
		return false;
	}
	if (!pcmCommunicationManager->m_nBuffersInEachChannel)
		pcmCommunicationManager->m_nBuffersInEachChannel = DEFAULT_BUFFERS_PER_CHANNEL;
	pcmCommunicationManager->m_dwModeFlags = LVDS_COMMUNICATION_STATUS_FULLSCEEN;
	
	mutex_init(&pcmCommunicationManager->m_mLockForChannels);
	INIT_LIST_HEAD(&pcmCommunicationManager->m_lhForAllocatedChannels);
	INIT_LIST_HEAD(&pcmCommunicationManager->m_lhForFreeChannels);
	pcmCommunicationManager->m_nFreeChannels = pcmCommunicationManager->m_dwMaximumCommunicationChannels - pcmCommunicationManager->m_dwStaticChannels;
	for (i=0; i<pcmCommunicationManager->m_dwStaticChannels; i++)
	{
		InitializeCommunicationChannel(pcmCommunicationManager->m_pccCommunicationChannel+i, i+1, pcmCommunicationManager->m_nBuffersInEachChannel);
		pcmCommunicationManager->m_pccCommunicationChannel[i].m_bPriority = pbConfigurations[2*i];
		pcmCommunicationManager->m_pccCommunicationChannel[i].m_bReliable = (pbConfigurations[2*i+1] != 0);
	}
	kfree(pbConfigurations);
	pbConfigurations = NULL;
	InitializeCommunicationPriorityQueue(&pcmCommunicationManager->m_cpqPriorityQueue);
	for (i=pcmCommunicationManager->m_dwStaticChannels; i<pcmCommunicationManager->m_dwMaximumCommunicationChannels; i++)
	{
		pcmCommunicationManager->m_pccCommunicationChannel[i].m_bInClosing = true;
		list_add_tail(&pcmCommunicationManager->m_pccCommunicationChannel[i].m_lhFreeNodeEntry, &pcmCommunicationManager->m_lhForFreeChannels);
	}
  	InitializeScheduleInfo(&pcmCommunicationManager->m_siScheduleInfo);
	pcmCommunicationManager->m_dwFrameSequenceId = 0;
	pcmCommunicationManager->m_dwChannelIdAllocated = 0;
	pcmCommunicationManager->m_bInClosing = false;
	pcmCommunicationManager->m_ptsIdleThread = kthread_create(IPUIdleFunc, pcmCommunicationManager, "IPUIdle");
	
	wake_up_process(pcmCommunicationManager->m_ptsIdleThread);
	pcmCommunicationManager->m_ptsScheduleThread = kthread_create_on_cpu(IPUScheduleFunc, pcmCommunicationManager, 3, "IPUScheduler");
	if (IS_ERR(pcmCommunicationManager->m_ptsScheduleThread))
	{
		printk("Can not crete kernel thread for IPU scheduler\n");
		pcmCommunicationManager->m_ptsScheduleThread = NULL;
		DeinitializeCommunicationManager(pcmCommunicationManager);
		return false;
	}
	if (sched_setscheduler(pcmCommunicationManager->m_ptsScheduleThread, SCHED_RR, &spParam))
	{
		printk("Can not set real time priority\n");
	}
	kthread_unpark(pcmCommunicationManager->m_ptsScheduleThread);
	return true;
}
	
void 
DeinitializeCommunicationManager(PCommunicationManager pcmCommunicationManager)
{
	uint32_t i;

	CHECK_PARAMETERS(pcmCommunicationManager);
	pcmCommunicationManager->m_bInClosing = true;

	while (pcmCommunicationManager->m_nFreeChannels + pcmCommunicationManager->m_dwStaticChannels < pcmCommunicationManager->m_dwMaximumCommunicationChannels)
	{
		while (true)
		{	
			PCommunicationChannel pccCommunicationChannel = NULL;
			mutex_lock(&pcmCommunicationManager->m_mLockForChannels);
			if (!list_empty(&pcmCommunicationManager->m_lhForAllocatedChannels))
			{
				pccCommunicationChannel = container_of(pcmCommunicationManager->m_lhForAllocatedChannels.next, CCommunicationChannel, m_lhFreeNodeEntry);
			}
			mutex_unlock(&pcmCommunicationManager->m_mLockForChannels);
			if (pccCommunicationChannel)
				DestroyCommunicationChannel(pcmCommunicationManager, pccCommunicationChannel);
			else
				break;
		}
		msleep(100);
	}
	for (i=0; i<pcmCommunicationManager->m_dwStaticChannels; i++)
	{
		pcmCommunicationManager->m_pccCommunicationChannel[i].m_bInClosing = true;
		CancelChannelTransmission(&pcmCommunicationManager->m_cpqPriorityQueue, &pcmCommunicationManager->m_pccCommunicationChannel[i]);
	}
	
	if (pcmCommunicationManager->m_ptsScheduleThread)
	{
		/* notify schedule thread stop */
		pcmCommunicationManager->m_siScheduleInfo.m_dwScheduleReason = IPU_SCHEDULE_REASON_COMMAND_BUFFER;
		pcmCommunicationManager->m_siScheduleInfo.m_ipucbCommandBuffer.m_dwCommandId = IPU_COMMAND_ID_STOP;
		complete(&pcmCommunicationManager->m_siScheduleInfo.m_ipucbCommandBuffer.m_cCommandArriving);
		kthread_stop(pcmCommunicationManager->m_ptsScheduleThread);
		pcmCommunicationManager->m_ptsScheduleThread = NULL;
	}
	if (pcmCommunicationManager->m_ptsIdleThread)
	{
		wake_up(&pcmCommunicationManager->m_cpqPriorityQueue.m_wqhEventForPendingList);
		kthread_stop(pcmCommunicationManager->m_ptsIdleThread);
		pcmCommunicationManager->m_ptsIdleThread = NULL;
	}
	pcmCommunicationManager->m_dwFrameSequenceId = 0;
	DeinitializeScheduleInfo(&pcmCommunicationManager->m_siScheduleInfo);
	DeinitializeCommunicationPriorityQueue(&pcmCommunicationManager->m_cpqPriorityQueue);
	for (i=0; i<pcmCommunicationManager->m_dwMaximumCommunicationChannels; i++)
	{
		FreeCommunicationBuffer(pcmCommunicationManager->m_pccCommunicationChannel + i, pcmCommunicationManager->m_pfbiBGFrameBuffer->device);
		DeinitializeCommunicationChannel(pcmCommunicationManager->m_pccCommunicationChannel + i);
	}
	kfree(pcmCommunicationManager->m_pccCommunicationChannel);
	pcmCommunicationManager->m_pccCommunicationChannel = NULL;
	INIT_LIST_HEAD(&pcmCommunicationManager->m_lhForFreeChannels);
	mutex_destroy(&pcmCommunicationManager->m_mLockForChannels);
	pcmCommunicationManager->m_dwMaximumCommunicationChannels = 0;
	pcmCommunicationManager->m_dwStaticChannels = 0;
	pcmCommunicationManager->m_pfbiBGFrameBuffer = NULL;
}

bool 
GetCommunicationManagerOfProperty(PCommunicationManager pcmCommunicationManager, uint8_t** ppbConfigurations)
{
	struct device_node* pdnDeviceNode = pcmCommunicationManager->m_pfbiBGFrameBuffer->device->of_node;
	struct device_node* pdnCommunicationManager = of_get_child_by_name(pdnDeviceNode, "communication_manager");
	pcmCommunicationManager->m_dwScalerForGraphicsMode = DEFAULT_SCALER_FOR_GRAPHICS_MODE;
  	pcmCommunicationManager->m_dwScalerForDataMode = DEFAULT_SCALER_FOR_DATA_MODE;
	pcmCommunicationManager->m_dwMaximumCommunicationChannels = 0;
	pcmCommunicationManager->m_dwStaticChannels = 0;
	pcmCommunicationManager->m_nBuffersInEachChannel = 0;
	*ppbConfigurations = NULL;
	if (!pdnCommunicationManager)
	{
		printk("Can not find DTB for CommunicationManager\n");
		return false;
	}
	of_property_read_u32(pdnCommunicationManager, "default_scaler_for_graphics_mode", &pcmCommunicationManager->m_dwScalerForGraphicsMode);
	of_property_read_u32(pdnCommunicationManager, "default_scaler_for_data_mode", &pcmCommunicationManager->m_dwScalerForDataMode);
	of_property_read_u32(pdnCommunicationManager, "maximum_channels", &pcmCommunicationManager->m_dwMaximumCommunicationChannels);
	of_property_read_u32(pdnCommunicationManager, "static_channels", &pcmCommunicationManager->m_dwStaticChannels);
	of_property_read_u32(pdnCommunicationManager, "default_buffers_per_channel", &pcmCommunicationManager->m_nBuffersInEachChannel);
    if (!pcmCommunicationManager->m_dwMaximumCommunicationChannels ||
		(pcmCommunicationManager->m_dwMaximumCommunicationChannels < pcmCommunicationManager->m_dwStaticChannels))
    {
    	printk("Invalid parameters for Communication Managern\n");
		return false;
    }
	if (pcmCommunicationManager->m_dwStaticChannels)
	{ 
		uint32_t i;
		*ppbConfigurations = (uint8_t*)kmalloc(pcmCommunicationManager->m_dwStaticChannels*2*sizeof(uint8_t), GFP_KERNEL);
		if (!*ppbConfigurations)
		{
			printk("Can not allocate memory for configurations\n");
			return false;
		}
		for (i=0; i<pcmCommunicationManager->m_dwStaticChannels; i++)
		{
			char szConfigurations[32];
			sprintf(szConfigurations, "channel_%d_configurations", i);
			(*ppbConfigurations)[2*i] = MAXIMUM_COMMUNICATION_PRIORITY;
			(*ppbConfigurations)[2*i+1] = 255;
			of_property_read_u8_array(pdnCommunicationManager, szConfigurations, (*ppbConfigurations)+2*i, 2);
			if (((*ppbConfigurations)[2*i] >= MAXIMUM_COMMUNICATION_PRIORITY) ||
				((*ppbConfigurations)[2*i+1] > 1))
			{
				kfree(*ppbConfigurations);
				*ppbConfigurations = NULL;
				printk("channel_%d_configurations error\n", i);
			    return false;
			}
		}
	}
	return true;
}

uint32_t GetPerBufferSizeForCommunicationChannel(PCommunicationManager pcmCommunicationManager)
{
	uint32_t dwPartitionSize, dwSizePerPixel;
	switch(pcmCommunicationManager->m_dwBPP)
	{
		case 16:
			dwSizePerPixel = 2;
			break;
		case 18:
		case 24:
		case 32:
			dwSizePerPixel = 4;
			break;
		default:
			dwSizePerPixel = 0;
	}
	dwPartitionSize = dwSizePerPixel*pcmCommunicationManager->m_dwXRes*pcmCommunicationManager->m_dwYRes;
	dwPartitionSize = (dwPartitionSize+PAGE_SIZE-1)/PAGE_SIZE*PAGE_SIZE;
	return dwPartitionSize;
}

bool 
AllocateStaticCommunicationChannels(PCommunicationManager pcmCommunicationManager)
{
	uint32_t dwDefaultBPP, dwLength;
	int32_t i;
	CHECK_PARAMETERS_AND_RETURN(pcmCommunicationManager, false);

	if (pcmCommunicationManager->m_pccCommunicationChannel[0].m_dmaaPhyBase != INVALID_PHYSICAL_ADDRESS)
	{
		/* static channels has already been allocated */
		return false;
	}
	/* allocate communication buffer for static channels
	*/
	dwDefaultBPP = pcmCommunicationManager->m_dwBPP = pcmCommunicationManager->m_pfbiBGFrameBuffer->var.bits_per_pixel;
	pcmCommunicationManager->m_dwXRes = pcmCommunicationManager->m_pfbiBGFrameBuffer->var.xres;
	pcmCommunicationManager->m_dwYRes = pcmCommunicationManager->m_pfbiBGFrameBuffer->var.yres;
	dwLength = pcmCommunicationManager->m_dwXRes*pcmCommunicationManager->m_dwYRes;
	dev_dbg(pcmCommunicationManager->m_pfbiBGFrameBuffer->device, 
		    "allocated StaticCommunicationChannels with DefaultBPP=%d, width*height=%d*%d\n", 
		    dwDefaultBPP, pcmCommunicationManager->m_pfbiBGFrameBuffer->var.xres, pcmCommunicationManager->m_pfbiBGFrameBuffer->var.yres);
	for (i=0; i<pcmCommunicationManager->m_dwStaticChannels; i++)
	{
		if (!AllocateCommunicationBuffer(pcmCommunicationManager->m_pccCommunicationChannel + i, pcmCommunicationManager->m_pfbiBGFrameBuffer->device, dwDefaultBPP, dwLength))
		{
			dev_err(pcmCommunicationManager->m_pfbiBGFrameBuffer->device, "can not allocate memory for StaticCommunicationChannels\n");
			goto Failed;
		}
	}
	return true;
Failed:
	for (--i; i>=0; i--)
	{
		FreeCommunicationBuffer(pcmCommunicationManager->m_pccCommunicationChannel + i, pcmCommunicationManager->m_pfbiBGFrameBuffer->device);
	}
	return false;
}

PCommunicationChannel 
CreateCommunicationChannel(PCommunicationManager pcmCommunicationManager, uint8_t nBuffers, uint8_t bPriority, uint8_t bReliable, void* pvUserAddress)
{
	uint32_t dwDefaultBPP, dwLength, idChannel;
	PCommunicationChannel pccCommunicationChannel = NULL;
    
	CHECK_PARAMETERS_AND_RETURN(pcmCommunicationManager && (bPriority < MAXIMUM_COMMUNICATION_PRIORITY), pccCommunicationChannel);

	if ((uint32_t)pvUserAddress % PAGE_SIZE != 0)
		return pccCommunicationChannel;
	if (pcmCommunicationManager->m_bInClosing)
		return pccCommunicationChannel;
	mutex_lock(&pcmCommunicationManager->m_mLockForChannels);
	if (!list_empty(&pcmCommunicationManager->m_lhForFreeChannels))
	{
		pccCommunicationChannel = container_of(pcmCommunicationManager->m_lhForFreeChannels.next, CCommunicationChannel, m_lhFreeNodeEntry);
		__list_del_entry(pcmCommunicationManager->m_lhForFreeChannels.next);
		pcmCommunicationManager->m_nFreeChannels--;
		idChannel = ++pcmCommunicationManager->m_dwChannelIdAllocated;
	}
	mutex_unlock(&pcmCommunicationManager->m_mLockForChannels);
	if (!pccCommunicationChannel)
		return pccCommunicationChannel;
	idChannel <<= 8;
	idChannel += pccCommunicationChannel - pcmCommunicationManager->m_pccCommunicationChannel;
	InitializeCommunicationChannel(pccCommunicationChannel, idChannel+1, (nBuffers == 0) ? pcmCommunicationManager->m_nBuffersInEachChannel : nBuffers);
    dwDefaultBPP = pcmCommunicationManager->m_dwBPP;
	dwLength = pcmCommunicationManager->m_dwXRes*pcmCommunicationManager->m_dwYRes;
	dev_dbg(pcmCommunicationManager->m_pfbiBGFrameBuffer->device, 
		    "allocated CommunicationChannel buffer with DefaultBPP=%d, width*height=%d*%d\n", 
		    dwDefaultBPP, pcmCommunicationManager->m_pfbiBGFrameBuffer->var.xres, pcmCommunicationManager->m_pfbiBGFrameBuffer->var.yres);
    if (AllocateCommunicationBuffer(pccCommunicationChannel, pcmCommunicationManager->m_pfbiBGFrameBuffer->device, dwDefaultBPP, dwLength))
	{
		pccCommunicationChannel->m_bPriority = bPriority;
		pccCommunicationChannel->m_bReliable = bReliable;
		mutex_lock(&pcmCommunicationManager->m_mLockForChannels);
		list_add_tail(&pccCommunicationChannel->m_lhFreeNodeEntry, &pcmCommunicationManager->m_lhForAllocatedChannels);
		mutex_unlock(&pcmCommunicationManager->m_mLockForChannels);
		if (current->mm != NULL)
		{
			/* calling process is not kernel. create map in calling process to share the communication buffer */
			struct vm_area_struct *vma = NULL;
			unsigned long dwMapSize = pccCommunicationChannel->m_cbSizePerPartition*pccCommunicationChannel->m_nBuffers;
			if (!pvUserAddress)
			{
				/* allocate virtual address in user space */
				pccCommunicationChannel->m_dwInUserAddress = vm_mmap(NULL, 0, dwMapSize, 
																	 PROT_WRITE | PROT_READ, MAP_ANONYMOUS | MAP_SHARED, 0);
					printk("vm_mmap map address %d, %x\n", pccCommunicationChannel->m_dwInUserAddress, current);
			}
			else
			{
				/* use user address instead */
				pccCommunicationChannel->m_dwInUserAddress = (uint32_t)pvUserAddress;
				pccCommunicationChannel->m_bVMIsAllocatedByUser = true;
			}
			vma = find_vma(current->mm, pccCommunicationChannel->m_dwInUserAddress);
			if ((vma == NULL) || (pccCommunicationChannel->m_dwInUserAddress < vma->vm_start) || 
				(pccCommunicationChannel->m_dwInUserAddress + dwMapSize > vma->vm_end))
			{
				printk("wrong vma for mmap\n");
				DestroyCommunicationChannel(pcmCommunicationManager, pccCommunicationChannel);
				return NULL;
			}
			/* make buffers bufferable */
			vma->vm_page_prot = pgprot_writecombine(vma->vm_page_prot);
			vma->vm_flags |= VM_IO;

			if (remap_pfn_range(vma, pccCommunicationChannel->m_dwInUserAddress, pccCommunicationChannel->m_dmaaPhyBase>>PAGE_SHIFT,
			    				dwMapSize, vma->vm_page_prot)) 
			{
				printk("mmap remap_pfn_range failed\n");
				DestroyCommunicationChannel(pcmCommunicationManager, pccCommunicationChannel);
				return NULL;
			}
		}
		else
		{
			/* no need to remap the memory */
			pccCommunicationChannel->m_dwInUserAddress = 0;
		}
		return pccCommunicationChannel;
	}
	/* no memory for buffer */
	DeinitializeCommunicationChannel(pccCommunicationChannel);
	dev_err(pcmCommunicationManager->m_pfbiBGFrameBuffer->device, "allocated CommunicationChannel buffer failed\n");
	mutex_lock(&pcmCommunicationManager->m_mLockForChannels);
	list_add_tail(&pccCommunicationChannel->m_lhFreeNodeEntry, &pcmCommunicationManager->m_lhForFreeChannels);
	pcmCommunicationManager->m_nFreeChannels++;
	mutex_unlock(&pcmCommunicationManager->m_mLockForChannels);
	return NULL;
}

void 
DestroyCommunicationChannel(PCommunicationManager pcmCommunicationManager, PCommunicationChannel pccCommunicationChannel)
{
	CHECK_PARAMETERS(pcmCommunicationManager && pccCommunicationChannel);
	if (pccCommunicationChannel->m_bInClosing)
		return;
		printk("+%s, %d\n", __func__, pccCommunicationChannel->m_bChannelId);
	pccCommunicationChannel->m_bInClosing = true;
	CancelChannelTransmission(&pcmCommunicationManager->m_cpqPriorityQueue, pccCommunicationChannel);
	if ((pccCommunicationChannel->m_dwInUserAddress != 0) && !pccCommunicationChannel->m_bVMIsAllocatedByUser)
	{
		vm_munmap(pccCommunicationChannel->m_dwInUserAddress, pccCommunicationChannel->m_cbSizePerPartition*pccCommunicationChannel->m_nBuffers);
		pccCommunicationChannel->m_dwInUserAddress = 0;
	}
	FreeCommunicationBuffer(pccCommunicationChannel, pcmCommunicationManager->m_pfbiBGFrameBuffer->device);
	DeinitializeCommunicationChannel(pccCommunicationChannel);
	mutex_lock(&pcmCommunicationManager->m_mLockForChannels);
	list_add_tail(&pccCommunicationChannel->m_lhFreeNodeEntry, &pcmCommunicationManager->m_lhForFreeChannels);
	pcmCommunicationManager->m_nFreeChannels++;
	mutex_unlock(&pcmCommunicationManager->m_mLockForChannels);
		printk("-%s\n", __func__);
}

void 
UpdateMetaData(PCommunicationManager pcmCommunicationManager, struct fb_info* pfbiFrameBuffer, int32_t xOffset, int32_t yOffset)
{
    struct mxcfb_info *mxc_fbi; 
    uint32_t dwMemOffset;
	
	CHECK_PARAMETERS(pcmCommunicationManager && pfbiFrameBuffer);

	mxc_fbi = (struct mxcfb_info *)pfbiFrameBuffer->par;
//	CHECK_PARAMETERS((mxc_fbi != NULL) && (mxc_fbi->default_bpp == 24));
	CHECK_PARAMETERS((xOffset == 0) && (yOffset % pfbiFrameBuffer->var.yres == 0));

	dwMemOffset = pfbiFrameBuffer->fix.line_length*yOffset + xOffset;
	if ((pcmCommunicationManager->m_dwModeFlags & 0xFF) == LVDS_COMMUNICATION_STATUS_DATAOBJECT)
	  *(uint32_t*)((uint8_t*)pfbiFrameBuffer->screen_base+dwMemOffset) = adwMapFromVideoMode[LVDS_COMMUNICATION_STATUS_IDLE];
	else
	  *(uint32_t*)((uint8_t*)pfbiFrameBuffer->screen_base+dwMemOffset) = adwMapFromVideoMode[pcmCommunicationManager->m_dwModeFlags & 0xFF];
	dma_sync_single_for_device(pfbiFrameBuffer->device, pfbiFrameBuffer->fix.smem_start+dwMemOffset, sizeof(uint32_t), DMA_TO_DEVICE);
	
}

void 
SetMetaDataForCommunicationChannel(PCommunicationManager pcmCommunicationManager, PCommunicationBufferNode pcbnCommuBufferNode, uint32_t cbSize)
{
	uint8_t* pbAddress;
	uint32_t dwOffset;
	
	CHECK_PARAMETERS(pcbnCommuBufferNode);
	pbAddress = (uint8_t*)pcbnCommuBufferNode->m_pccCommunicationChannel->m_pvInKernelAddress;
	dwOffset = pcbnCommuBufferNode->m_pccCommunicationChannel->m_cbSizePerPartition * pcbnCommuBufferNode->m_uBufferIndex;
	pbAddress += dwOffset;
	*(uint32_t*)pbAddress = adwMapFromVideoMode[LVDS_COMMUNICATION_STATUS_DATAOBJECT];
	dma_sync_single_for_device(pcmCommunicationManager->m_pfbiBGFrameBuffer->device, pcbnCommuBufferNode->m_pccCommunicationChannel->m_dmaaPhyBase+dwOffset, cbSize, DMA_TO_DEVICE);
}

bool 
SetCommunicationMode(PCommunicationManager pcmCommunicationManager, uint32_t dwCommunicationMode)
{
	CHECK_PARAMETERS_AND_RETURN(pcmCommunicationManager, false);

	if (pcmCommunicationManager->m_dwModeFlags == dwCommunicationMode)
		return true;   

	switch (pcmCommunicationManager->m_dwModeFlags)
	{
		case LVDS_COMMUNICATION_STATUS_IDLE:
		{	/* the next swap buffer will update the video mode */
			switch (dwCommunicationMode)
			{
				case LVDS_COMMUNICATION_STATUS_CAMERA:
				case LVDS_COMMUNICATION_STATUS_FULLSCEEN:
				case LVDS_COMMUNICATION_STATUS_WINDOW:
				case LVDS_COMMUNICATION_STATUS_POPUP:
					pcmCommunicationManager->m_dwModeFlags = dwCommunicationMode;
					pcmCommunicationManager->m_siScheduleInfo.m_dwScalerForCommunicationChannel = pcmCommunicationManager->m_dwScalerForGraphicsMode;
					break;
				case LVDS_COMMUNICATION_STATUS_DATAOBJECT:
					pcmCommunicationManager->m_dwModeFlags = dwCommunicationMode;
					pcmCommunicationManager->m_siScheduleInfo.m_dwScalerForCommunicationChannel = pcmCommunicationManager->m_dwScalerForDataMode;
					break;
			}
			break;
		}
		case LVDS_COMMUNICATION_STATUS_CAMERA:
		case LVDS_COMMUNICATION_STATUS_FULLSCEEN:
		case LVDS_COMMUNICATION_STATUS_WINDOW:
		case LVDS_COMMUNICATION_STATUS_POPUP:
		{
			switch (dwCommunicationMode)
			{
				case LVDS_COMMUNICATION_STATUS_IDLE:
					/* immediately update the meta data */
					pcmCommunicationManager->m_dwModeFlags = LVDS_COMMUNICATION_STATUS_IDLE;
					pcmCommunicationManager->m_siScheduleInfo.m_dwScalerForCommunicationChannel = 0;
					UpdateMetaData(pcmCommunicationManager, pcmCommunicationManager->m_pfbiBGFrameBuffer, 0, pcmCommunicationManager->m_pfbiBGFrameBuffer->var.yoffset);
					break;
				case LVDS_COMMUNICATION_STATUS_CAMERA:
				case LVDS_COMMUNICATION_STATUS_FULLSCEEN:
				case LVDS_COMMUNICATION_STATUS_WINDOW:
				case LVDS_COMMUNICATION_STATUS_POPUP:
					/* the next swap buffer will update the video mode */
					pcmCommunicationManager->m_dwModeFlags = dwCommunicationMode;
					break;
				case LVDS_COMMUNICATION_STATUS_DATAOBJECT:
					/* first enter to the idle state */
					pcmCommunicationManager->m_dwModeFlags = LVDS_COMMUNICATION_STATUS_IDLE;
					UpdateMetaData(pcmCommunicationManager, pcmCommunicationManager->m_pfbiBGFrameBuffer, 0, pcmCommunicationManager->m_pfbiBGFrameBuffer->var.yoffset);
					pcmCommunicationManager->m_dwModeFlags = dwCommunicationMode;
					pcmCommunicationManager->m_siScheduleInfo.m_dwScalerForCommunicationChannel = pcmCommunicationManager->m_dwScalerForDataMode;
					break;
			}
			break;
		}
		case LVDS_COMMUNICATION_STATUS_DATAOBJECT:
		{
			switch (dwCommunicationMode)
			{
				case LVDS_COMMUNICATION_STATUS_IDLE:
				case LVDS_COMMUNICATION_STATUS_CAMERA:
				case LVDS_COMMUNICATION_STATUS_FULLSCEEN:
				case LVDS_COMMUNICATION_STATUS_WINDOW:
				case LVDS_COMMUNICATION_STATUS_POPUP:
					/* first enter to the idle state */
					/* the next swap buffer will update to the real video mode */
					pcmCommunicationManager->m_dwModeFlags = dwCommunicationMode;
					pcmCommunicationManager->m_siScheduleInfo.m_dwScalerForCommunicationChannel = pcmCommunicationManager->m_dwScalerForGraphicsMode;
					break;
			}
		}
		break;
	}
	return true;
}

/*
static jmp_buf env;

void 
ExceptionHandlerForScheduler(int Sig)
{
	printk("Enter Exception Handler with Signal = %d\n", Sig);
	siglongjmp(env, 1);
}
*/

int 
IPUScheduleFunc(void* pvParam)
{
	PCommunicationManager pcmCommuManager = (PCommunicationManager)pvParam;
	struct mxcfb_info *mxc_fbi;
	printk("IPU schedule thread started\n");
/*	signal(SIGFPE, ExceptionHandlerForScheduler);
	sigsetjmp(env, 1);
*/
	while (!kthread_should_stop())
	{			
		uint32_t dwScheduleReason = 0;
		uint32_t dwFrameSequenceId; 
		
		wait_for_completion(&pcmCommuManager->m_siScheduleInfo.m_ipucbCommandBuffer.m_cCommandArriving);
		dwFrameSequenceId = pcmCommuManager->m_dwFrameSequenceId;
		if (pcmCommuManager->m_siScheduleInfo.m_dwDelaySchedule == 1)
		{
			pcmCommuManager->m_siScheduleInfo.m_dwDelaySchedule = 0;
			dwScheduleReason |= IPU_SCHEDULE_REASON_DELAY_SCHEDULE;
			if (!(pcmCommuManager->m_siScheduleInfo.m_dwScheduleReason & ~IPU_SCHEDULE_REASON_DELAY_SCHEDULE))
			{
				/* check if there is command pending */
				if (pcmCommuManager->m_siScheduleInfo.m_ipucbCommandBuffer.m_dwNeedSchedule)
				{
					pcmCommuManager->m_siScheduleInfo.m_ipucbCommandBuffer.m_dwNeedSchedule = 0;
					dwScheduleReason |= IPU_SCHEDULE_REASON_COMMAND_BUFFER;
				}
				/* during this period, we can not handle another communication channel request */
			}
		}
		else if (pcmCommuManager->m_siScheduleInfo.m_dwDelaySchedule & 4)
		{
			if (pcmCommuManager->m_siScheduleInfo.m_dwDelaySchedule & 2)
				dwScheduleReason |= IPU_SCHEDULE_REASON_TRANSMITTED;
			pcmCommuManager->m_siScheduleInfo.m_dwDelaySchedule = 0;
			dwScheduleReason |= IPU_SCHEDULE_REASON_COMMAND_BUFFER_CONTINUOUS;
		}
		else
		{	
			if (pcmCommuManager->m_siScheduleInfo.m_dwDelaySchedule == 2)
			{
				pcmCommuManager->m_siScheduleInfo.m_dwDelaySchedule = 0;
				dwScheduleReason |= IPU_SCHEDULE_REASON_TRANSMITTED;
			}
			/* communication channel has higher priority */
			if (!(pcmCommuManager->m_siScheduleInfo.m_dwScheduleReason & ~IPU_SCHEDULE_REASON_TRANSMITTED) &&
					pcmCommuManager->m_cpqPriorityQueue.m_dwNeedSchedule && 
					pcmCommuManager->m_siScheduleInfo.m_dwScalerForCommunicationChannel &&
					(dwFrameSequenceId % pcmCommuManager->m_siScheduleInfo.m_dwScalerForCommunicationChannel == 0))
			{
				/* the next channel request can only be handled after the current finished */
				pcmCommuManager->m_cpqPriorityQueue.m_dwNeedSchedule = 0;
				dwScheduleReason |= IPU_SCHEDULE_REASON_COMMU_CHANNEL;
			}
			else if (!(pcmCommuManager->m_siScheduleInfo.m_dwScheduleReason & ~IPU_SCHEDULE_REASON_DELAY_MASK) &&
								pcmCommuManager->m_siScheduleInfo.m_ipucbCommandBuffer.m_dwNeedSchedule)
			{
				/* even it is possible that command can be happend in the same time as channel request, it is impossible to handle in the same time */
				pcmCommuManager->m_siScheduleInfo.m_ipucbCommandBuffer.m_dwNeedSchedule = 0;
				dwScheduleReason |= IPU_SCHEDULE_REASON_COMMAND_BUFFER;
			}
		}
		if (!dwScheduleReason)
			goto End;
		pcmCommuManager->m_siScheduleInfo.m_dwScheduleReason |= dwScheduleReason;
		/*	printk("Receive command in IPU scheduler : %d\n", pcmCommuManager->m_ipucbCommandBuffer.m_dwCommandId);
		*/
		/* there are up to 3 different schedule reason :
		   1. delay schedule which is used to confirm that the current communication channel has been transmitted
		   2. communication channel request
		   3. command buffer
		   Please notice that for each type, the next trigger can never been happened before finishing processing the current one
		   The only possible combination is 1+3
		   In order to avoid using spinlock in interrupt handler, we need to handle it carefully
		*/
		if (pcmCommuManager->m_siScheduleInfo.m_dwScheduleReason & IPU_SCHEDULE_REASON_TRANSMITTED)
		{
			IPUHandleCommunicationChannelTransmitted(pcmCommuManager);
		}
		dwScheduleReason = pcmCommuManager->m_siScheduleInfo.m_dwScheduleReason; /* make a snapshot */
		if (dwScheduleReason == IPU_SCHEDULE_REASON_DELAY_SCHEDULE)
		{ 
			IPUHandleDelaySchedule(pcmCommuManager);
		}
		else
		{ 
			if (dwScheduleReason == IPU_SCHEDULE_REASON_COMMU_CHANNEL)
			{
				IPUHandleCommunicationChannelTransmission(pcmCommuManager);
			}
			else if (dwScheduleReason & IPU_SCHEDULE_REASON_COMMAND_BUFFER)
			{
				switch (pcmCommuManager->m_siScheduleInfo.m_ipucbCommandBuffer.m_dwCommandId)
				{
					case IPU_COMMAND_ID_STOP :
						pcmCommuManager->m_siScheduleInfo.m_ipucbCommandBuffer.m_iResult = 0;
						InterlockedAnd(&pcmCommuManager->m_siScheduleInfo.m_dwScheduleReason, ~dwScheduleReason);
						complete(&pcmCommuManager->m_siScheduleInfo.m_ipucbCommandBuffer.m_cCommandCompleted);
						return 0;
					case IPU_COMMAND_ID_SET_PARAMETER :
						IPUSetParameter(pcmCommuManager, dwScheduleReason & (IPU_SCHEDULE_REASON_DELAY_SCHEDULE | IPU_SCHEDULE_REASON_COMMAND_BUFFER_CONTINUOUS));
						break;
					case IPU_COMMAND_ID_PANE_DISPLAY :
						IPUPaneDisplay(pcmCommuManager, dwScheduleReason & IPU_SCHEDULE_REASON_DELAY_SCHEDULE);
						break;
					case IPU_COMMAND_ID_SET_GLOBALALPHA :
						IPUSetGlobalAlpha(pcmCommuManager, dwScheduleReason & IPU_SCHEDULE_REASON_DELAY_SCHEDULE);
						break;
					case IPU_COMMAND_ID_SET_COLORKEY :
						IPUSetColorKey(pcmCommuManager, dwScheduleReason & IPU_SCHEDULE_REASON_DELAY_SCHEDULE);
						break;
					case IPU_COMMAND_ID_SET_LOCALALPHA :
						IPUSetLocalAlpha(pcmCommuManager, dwScheduleReason & IPU_SCHEDULE_REASON_DELAY_SCHEDULE);
						break;
					case IPU_COMMAND_ID_ALPHACHANNEL_PANE :
						IPUAlphaChannelPaneInfo(pcmCommuManager, dwScheduleReason & IPU_SCHEDULE_REASON_DELAY_SCHEDULE);
						break;
					case IPU_COMMAND_ID_SET_OVERLAYPOS :
						IPUSetOverlayPos(pcmCommuManager, dwScheduleReason & IPU_SCHEDULE_REASON_DELAY_SCHEDULE);
						break;
					case IPU_COMMAND_ID_BLANK :
						IPUBlankOverlay(pcmCommuManager, dwScheduleReason & IPU_SCHEDULE_REASON_DELAY_SCHEDULE);
						break;
					case IPU_COMMAND_ID_SET_MODE :
						IPUSetCommunicationMode(pcmCommuManager, dwScheduleReason & IPU_SCHEDULE_REASON_DELAY_SCHEDULE);
						break;
					default :
						if (dwScheduleReason & IPU_SCHEDULE_REASON_DELAY_SCHEDULE)
							IPUHandleDelaySchedule(pcmCommuManager);
						pcmCommuManager->m_siScheduleInfo.m_ipucbCommandBuffer.m_iResult = -EINVAL;
						InterlockedAnd(&pcmCommuManager->m_siScheduleInfo.m_dwScheduleReason, ~IPU_SCHEDULE_REASON_COMMAND_BUFFER);
					  	complete(&pcmCommuManager->m_siScheduleInfo.m_ipucbCommandBuffer.m_cCommandCompleted);
					  	break;
				}
			}
		}
End:
	 	mxc_fbi = (struct mxcfb_info*)pcmCommuManager->m_pfbiBGFrameBuffer->par;
	  	ipu_clear_irq(mxc_fbi->ipu, mxc_fbi->ipu_ch_irq);
	  	ipu_enable_irq(mxc_fbi->ipu, mxc_fbi->ipu_ch_irq);
	}
	printk("IPU schedule thread exited\n");
	return 0;
}

int 
IPUIdleFunc(void* pvParam)
{
	PCommunicationManager pcmCommuManager = (PCommunicationManager)pvParam;
	PCommunicationPriorityQueue pcpqQueue = &pcmCommuManager->m_cpqPriorityQueue;
	printk("IPU idle thread started\n");
	while (true)
	{
		wait_event(pcpqQueue->m_wqhEventForPendingList, (pcpqQueue->m_nItemsInPendingList > 0) || pcmCommuManager->m_bInClosing);
		/*check if need to exit */
		if (pcmCommuManager->m_bInClosing)
			break;
		msleep(CHECK_TIME_PERIOD);
		CheckPendingQueueTimeout(pcpqQueue, pcmCommuManager->m_dwFrameSequenceId);
	}
	printk("IPU idle thread exited\n");
	return 0;
}
