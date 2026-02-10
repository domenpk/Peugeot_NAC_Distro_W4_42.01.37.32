#ifndef __COMMUNICATE_FB_H
#define __COMMUNICATE_FB_H

#define MAXIMUM_COMMUNICATION_CHANNELS         8
#define STATIC_COMMUNICATION_CHANNELS          4
#define MAXIMUM_COMMUNICATION_PRIORITY         4
#define DEFAULT_BUFFERS_PER_CHANNEL            2

#define LVDS_COMMUNICATION_STATUS_IDLE         0
#define LVDS_COMMUNICATION_STATUS_CAMERA       1
#define LVDS_COMMUNICATION_STATUS_FULLSCEEN    2
#define LVDS_COMMUNICATION_STATUS_WINDOW       3
#define LVDS_COMMUNICATION_STATUS_POPUP        4
#define LVDS_COMMUNICATION_STATUS_DATAOBJECT   5

#define MAX_NUM_OF_BUFFERS                     4

#define TRANSMISSION_STATE_IDLE                0
#define TRANSMISSION_STATE_WAIT_TRANSMIT       1
#define TRANSMISSION_STATE_IN_TRANSMIT         2
#define TRANSMISSION_STATE_WAIT_RESPONSE       3
#define TRANSMISSION_STATE_WAIT_RETRANSMIT     4

typedef struct _CCommunicationBufferNode
{
	struct list_head m_lhEntryForQueue;
	struct _CCommunicationChannel* m_pccCommunicationChannel;
	uint32_t m_uBufferIndex;
	uint32_t m_uTransmissionId;
	uint32_t m_uTransmissionState;
	uint32_t m_dwTimeoutForRetransmit;
} CCommunicationBufferNode, *PCommunicationBufferNode;

typedef struct _CCommunicationChannel
{
	struct semaphore m_sForBuffers;
	struct mutex m_mLock;
	uint32_t m_dwDefaultBPP;
	uint32_t m_cbSizePerPartition;
	uint32_t m_cbRealSizePerFrame;
	uint32_t m_nBuffers;
	dma_addr_t m_dmaaPhyBase;
	void* m_pvInKernelAddress;
	uint32_t m_dwOffsetForPageAlign;
	uint32_t m_dwInUserAddress;
	uint8_t m_bChannelId;
	uint8_t m_bPriority;
	uint8_t m_bReliable;
	uint8_t m_bCurPartitionInUse;
	CCommunicationBufferNode m_acbnBufferNode[MAX_NUM_OF_BUFFERS];
	struct list_head m_lhFreeNodeEntry;
	bool m_bVMIsAllocatedByUser;
	bool m_bInClosing;
} CCommunicationChannel, *PCommunicationChannel;

typedef struct _CCommunicationPriorityQueue
{
	uint32_t m_dwNeedSchedule;
	uint32_t m_dwPriorityMask;
	struct list_head m_alhPriorityQueue[MAXIMUM_COMMUNICATION_PRIORITY];
	struct list_head m_lhPendingForReply;
  	wait_queue_head_t m_wqhEventForPendingList;
	uint32_t m_nItemsInPendingList;
	spinlock_t m_slLockForQueue;
} CCommunicationPriorityQueue, *PCommunicationPriorityQueue;

typedef struct _CIPUCommandFrameBufferInfo
{ 
	struct fb_info* m_pfbiFrameBuffer;
	void* m_pvFBVirtualAddress;
	dma_addr_t m_dmaaFBPhysicalAddress;
	uint32_t m_dwFBSize;
	void* m_pvAlphaVirtualAddress0;
	dma_addr_t m_dmaaAlphaPhysicalAddress0;
	void* m_pvAlphaVirtualAddress1;
	dma_addr_t m_dmaaAlphaPhysicalAddress1;
	uint32_t m_dwAlphaSize;
	struct fb_var_screeninfo *m_pfbvsVar;
	bool m_bOnTheFly;
} CIPUCommandFrameBufferInfo, *PIPUCommandFrameBufferInfo;

typedef struct _CSize
{
	uint32_t m_cx;
	uint32_t m_cy;
} CSize, *PSize;

typedef struct _CPoint
{
	int32_t m_x;
	int32_t m_y;
} CPoint, *PPoint;

typedef struct _CIPUCommandPaneInfo
{
	struct fb_info* m_pfbiFrameBuffer;
	dma_addr_t m_dmaaBaseAddr;
	dma_addr_t m_dmaaAlpha;
	CSize m_sFrame;
	uint32_t m_dwStride;
	CPoint m_pOffset;
} CIPUCommandPaneInfo, *PIPUCommandPaneInfo;

typedef struct _CGlobalAlphaInfo
{
	struct fb_info* m_pfbiFrameBuffer;
	bool m_bEnableGlobalAlpha;
	int m_iAlphaValue;
} CGlobalAlphaInfo, *PGlobalAlphaInfo;

typedef struct _CColorKeyInfo
{
	struct fb_info* m_pfbiFrameBuffer;
	bool m_bEnableColorKey;
	uint32_t m_dwColorKey;
} CColorKeyInfo, *PColorKeyInfo;

typedef struct _CBlankInfo
{
	struct fb_info* m_pfbiFrameBuffer;
} CBlankInfo, *PBlankInfo;

typedef struct _CSetLocalAlphaInfo
{
	struct fb_info* m_pfbiFrameBuffer;
	bool m_bEnableAlpha;
	bool m_bAlphaInPixel;
	void* m_pvAlphaVirtualAddress0;
	dma_addr_t m_dmaaAlphaPhysicalAddress0;
	void* m_pvAlphaVirtualAddress1;
	dma_addr_t m_dmaaAlphaPhysicalAddress1;
	uint32_t m_dwAlphaSize;
} CSetLocalAlphaInfo, *PSetLocalAlphaInfo;

typedef struct _CAlphaChannelPaneInfo
{
	struct fb_info* m_pfbiFrameBuffer;
	dma_addr_t m_dmaaBase;
} CAlphaChannelPaneInfo, *PAlphaChannelPaneInfo;

typedef struct _CSetOverlayPosInfo
{
	struct fb_info* m_pfbiFrameBuffer;
	CPoint m_pOffset;
} CSetOverlayPosInfo, *PSetOverlayPosInfo;

typedef struct _CSetCommunicationMode
{
	struct fb_info* m_pfbiFrameBuffer;
	uint32_t m_dwNewCommunicationMode;
	uint32_t m_dwCurCommunicationMode;
} CSetCommunicationMode, *PCommunicationMode;

#define IPU_COMMAND_ID_SET_PARAMETER     1
#define IPU_COMMAND_ID_PANE_DISPLAY      2
#define IPU_COMMAND_ID_SET_GLOBALALPHA   3
#define IPU_COMMAND_ID_SET_COLORKEY      4
#define IPU_COMMAND_ID_BLANK             5
#define IPU_COMMAND_ID_SET_LOCALALPHA    6
#define IPU_COMMAND_ID_ALPHACHANNEL_PANE 7
#define IPU_COMMAND_ID_SET_OVERLAYPOS    8
#define IPU_COMMAND_ID_SET_MODE          9
#define IPU_COMMAND_ID_STOP              0xFFFFFFFF

typedef struct _CIPUCommandBuffer
{
	uint32_t m_dwNeedSchedule;
	uint32_t m_dwCommandId;
	union
	{
		CIPUCommandFrameBufferInfo m_aipucfbiFrameBufferInfo[2];
		CIPUCommandPaneInfo m_aipucpiPaneInfo[2];
		CGlobalAlphaInfo m_gaiGlobalAlphaInfo;
		CColorKeyInfo m_ckiColorKeyInfo;
		CBlankInfo m_biBlankInfo;
		CSetLocalAlphaInfo m_slaiSetLocalAlphaInfo;
		CAlphaChannelPaneInfo m_acpiAlphaChannelPaneInfo;
		CSetOverlayPosInfo m_sopiSetOverlayPosInfo;
		CSetCommunicationMode m_scmSetCommunicationMode;
	};
	int32_t m_iResult;
	struct completion m_cCommandArriving;
	struct completion m_cCommandCompleted;
} CIPUCommandBuffer, * PIPUCommandBuffer;

#define IPU_SCHEDULE_REASON_NONE               0
#define IPU_SCHEDULE_REASON_DELAY_SCHEDULE     1
#define IPU_SCHEDULE_REASON_TRANSMITTED        2
#define IPU_SCHEDULE_REASON_CLOSING            4
#define IPU_SCHEDULE_REASON_DELAY_MASK         7
#define IPU_SCHEDULE_REASON_COMMU_CHANNEL    256
#define IPU_SCHEDULE_REASON_COMMAND_BUFFER   512
#define IPU_SCHEDULE_REASON_COMMAND_BUFFER_CONTINUOUS  1024

typedef struct _CSchedulerInfo
{
	uint32_t m_dwScheduleReason;
	uint32_t m_dwWaitForVSync;
	uint32_t m_dwDelaySchedule;
	uint32_t m_dwScalerForCommunicationChannel;
	CIPUCommandBuffer m_ipucbCommandBuffer;
	dma_addr_t m_dmaaBGCur;
	CSize m_sBGSize;
	uint32_t m_dwStride;
	CPoint m_pOffset;
	bool m_bIsOverlayEnabled;
	uint32_t m_dwGlobalAlphaFlags;
	int32_t m_iAlphaValue;
	uint32_t m_dwColorKeyFlags;
	uint32_t m_dwColorKey;
	uint32_t m_dwSavedMetaData;
	PCommunicationBufferNode m_pcbnChannelBufferBeingTransmitted;
} CSchedulerInfo, *PScheduleInfo;

typedef struct _CCommunicationManager
{ 	
	struct fb_info * m_pfbiBGFrameBuffer;
	uint32_t m_dwXRes;
	uint32_t m_dwYRes;
	uint32_t m_dwBPP;
	uint32_t m_dwMaximumCommunicationChannels;
	uint32_t m_dwStaticChannels;
	uint32_t m_nBuffersInEachChannel;
	uint32_t m_dwModeFlags;
	struct mutex m_mLockForChannels;
	PCommunicationChannel m_pccCommunicationChannel;
	struct list_head m_lhForAllocatedChannels;
	struct list_head m_lhForFreeChannels;
	uint32_t m_nFreeChannels;
	CCommunicationPriorityQueue m_cpqPriorityQueue;
	CSchedulerInfo m_siScheduleInfo;
	uint32_t m_dwFrameSequenceId;
	uint32_t m_dwScalerForGraphicsMode;
	uint32_t m_dwScalerForDataMode;
	struct task_struct * m_ptsIdleThread;
	struct task_struct * m_ptsScheduleThread;
	uint32_t m_dwChannelIdAllocated;
	bool m_bInClosing;
} CCommunicationManager, *PCommunicationManager;

extern uint32_t adwMapFromVideoMode[];

void InitializeCommunicationChannel(PCommunicationChannel pccCommunicationChannel, uint8_t bChannelId, uint32_t nBuffers);
void DeinitializeCommunicationChannel(PCommunicationChannel pccCommunicationChannel);
bool AllocateCommunicationBuffer(PCommunicationChannel pccCommunicationChannel, struct device* pdDevice, uint32_t dwDefaultBPP, uint32_t dwLength);
void FreeCommunicationBuffer(PCommunicationChannel pccCommunicationChannel, struct device* pdDevice);
bool InitializeCommunicationPriorityQueue(PCommunicationPriorityQueue pCommunicationPriorityQueue);
void DeinitializeCommunicationPriorityQueue(PCommunicationPriorityQueue pCommunicationPriorityQueue);
int AddCommunicationChannelToTransmitEx(PCommunicationPriorityQueue pCommunicationPriorityQueue, PCommunicationChannel pccCommunicationChannel, void* pvAddress, uint32_t cbSize);
static inline int AddCommunicationChannelToTransmit(PCommunicationPriorityQueue pCommunicationPriorityQueue, PCommunicationChannel pccCommunicationChannel)
{
	return AddCommunicationChannelToTransmitEx(pCommunicationPriorityQueue, pccCommunicationChannel, NULL, 0);
}
PCommunicationBufferNode RemoveHighestPriorityCommunicationChannel(PCommunicationPriorityQueue pCommunicationPriorityQueue);
void AddCommunicationChannelToPendingQueue(PCommunicationPriorityQueue pCommunicationPriorityQueue, PCommunicationBufferNode pcbnCommuBufferNode, uint32_t dwCureTimeStamp);
bool CheckPendingQueueTimeout(PCommunicationPriorityQueue pCommunicationPriorityQueue, uint32_t dwCurTimeStamp);
bool OnHandleChannelTransmitFinished(PCommunicationPriorityQueue pCommunicationPriorityQueue, uint32_t dwTransmitId);
void CancelChannelTransmission(PCommunicationPriorityQueue pCommunicationPriorityQueue, PCommunicationChannel pccCommunicationChannel);
void InitializeIPUCommandBuffer(PIPUCommandBuffer pipucbCommandBuffer);
void DeinitializeIPUCommandBuffer(PIPUCommandBuffer pipucbCommandBuffer);
void InitializeScheduleInfo(PScheduleInfo psiScheduleInfo);
void DeinitializeScheduleInfo(PScheduleInfo psiScheduleInfo);
bool InitializeCommunicationManager(PCommunicationManager pcmCommunicationManager, struct fb_info* pfbiFrameBuffer);
void DeinitializeCommunicationManager(PCommunicationManager pcmCommunicationManager);
bool GetCommunicationManagerOfProperty(PCommunicationManager pcmCommunicationManager, uint8_t** ppbConfigurations);
uint32_t GetPerBufferSizeForCommunicationChannel(PCommunicationManager pcmCommunicationManager);
bool AllocateStaticCommunicationChannels(PCommunicationManager pcmCommunicationManager);
PCommunicationChannel CreateCommunicationChannel(PCommunicationManager pcmCommunicationManager, uint8_t nBuffer, uint8_t bPriority, uint8_t bReliable, void* pvUserAddress);
void DestroyCommunicationChannel(PCommunicationManager pcmCommunicationManager, PCommunicationChannel pccCommunicationChannel);
void UpdateMetaData(PCommunicationManager pcmCommunicationManager, struct fb_info* pfbiFrameBuffer, int32_t xOffset, int32_t yOffset);
static inline uint32_t
SetFBMetaData(struct fb_info* pfbiFrameBuffer, uint32_t dwOffset, uint32_t dwValue)
{
	uint32_t* pdw = (uint32_t*)(pfbiFrameBuffer->screen_base+dwOffset);
	uint32_t dwOldValue = *pdw;
	*pdw = dwValue == 0 ? adwMapFromVideoMode[LVDS_COMMUNICATION_STATUS_IDLE] : dwValue;
	dma_sync_single_for_device(pfbiFrameBuffer->device, pfbiFrameBuffer->fix.smem_start+dwOffset, sizeof(uint32_t), DMA_TO_DEVICE);
	return dwOldValue;
}
static inline void 
RestoreBGFrameMetaData(PCommunicationManager pcmCommunicationManager)
{
	SetFBMetaData(pcmCommunicationManager->m_pfbiBGFrameBuffer, pcmCommunicationManager->m_siScheduleInfo.m_dmaaBGCur-pcmCommunicationManager->m_pfbiBGFrameBuffer->fix.smem_start,
								pcmCommunicationManager->m_siScheduleInfo.m_dwSavedMetaData);
	pcmCommunicationManager->m_siScheduleInfo.m_dwSavedMetaData = 0;
}
void SetMetaDataForCommunicationChannel(PCommunicationManager pcmCommunicationManager, PCommunicationBufferNode pcbnCommuBufferNode, uint32_t cbSize);
bool SetCommunicationMode(PCommunicationManager pcmCommunicationManager, uint32_t dwCommunicationMode);

extern int IPUHandleCommunicationChannelTransmission(PCommunicationManager pcmCommuManager);
extern int IPUHandleDelaySchedule(PCommunicationManager pcmCommuManager);
extern int IPUHandleCommunicationChannelTransmitted(PCommunicationManager pcmCommuManager);
extern int IPUSetParameter(PCommunicationManager pcmCommuManager, uint32_t dwScheduleFlags);
extern int IPUPaneDisplay(PCommunicationManager pcmCommuManager, bool bDelaySchedule);
extern int IPUSetGlobalAlpha(PCommunicationManager pcmCommuManager, bool bDelaySchedule);
extern int IPUSetColorKey(PCommunicationManager pcmCommuManager, bool bDelaySchedule);
extern int IPUSetLocalAlpha(PCommunicationManager pcmCommuManager, bool bDelaySchedule);
extern int IPUSetOverlayPos(PCommunicationManager pcmCommuManager, bool bDelaySchedule);
extern int IPUAlphaChannelPaneInfo(PCommunicationManager pcmCommuManager, bool bDelaySchedule);
extern int IPUBlankOverlay(PCommunicationManager pcmCommuManager, bool bDelaySchedule);
extern int IPUSetCommunicationMode(PCommunicationManager pcmCommuManager, bool bDelaySchedule);

#endif

