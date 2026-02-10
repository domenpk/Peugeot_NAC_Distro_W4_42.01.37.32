/*
 *  LVDS Driver Wave1_5: Log & Trace
 *  For more details look to LVDS_Debug design object V3 or later.
 *
 *  implements LVDS driver tracing interface to user L&T
 *
 *  Copyright (c) Continental AG and subsidiaries 2013,2014
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 2 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *   Module-History
 *   Date           Author                Reason
 *   13.04.2016     Iulian Ungureanu      Remove klocwork warning (MRNEVSgp#18967)
 *   01.08.2014     Olivia POPA           Return error if kernel/user space write failed
 *   25.07.2014     Alexandru OANA        added function for logging of 4 ints
 *   23.05.2014     Alexandru OANA        added multiple filters functionality
 *   19.12.2013     Andrei Zanoaga        added new makelog function, corrected mask for ID.
 *   09.12.2013     Andrei Zanoaga        minor changes
 *   25.11.2013     Andrei Zanoaga        added touch feature
 *   13.08.2013     Andrei Zanoaga        filtering improvements
 *   05.08.2013     Andrei Zanoaga        Added Ascii & big endian printing
 *   17.04.2013     Andrei Zanoaga        First version
 */

#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/workqueue.h>
#include <asm/uaccess.h>
#include <linux/slab.h>
#include <linux/circ_buf.h>
#include <linux/spinlock.h>
#include <asm/byteorder.h>
#include "lvds_trace.h"




/* *** circualr buffer *** */

#define RING_SIZE                         (1<<12U)
#define IS_POSITIVE_POWER_OF_2(x) ( !((x) & ((x)-1)) && ((x)>0) )
#define RING_PADDING            0x00U

static bool ENABLE_RING_BUFFER = true;
static bool ENABLE_STATIC_ARRAY = true;
static unsigned int gLVTRFilters[MAX_NO_LVTR_FILTERS] = {0};
static unsigned int gActiveLVTRFilters = 0;
static struct mutex gLVTRMutex;


#if   (!IS_POSITIVE_POWER_OF_2(RING_SIZE))
    #error "Trace ring buffer size must be power of 2, otherwise will not work!"
#endif

#if (ENTRY_MAX_DATA_SIZE > 512)
    #error "Param to big. Be carefull at stack overflows !"
#endif



spinlock_t  RingSpin ;
/* globals */
struct circ_buf   TraceRngBuf;

/* *** error array *** */

struct error_array
{
    unsigned int                    lostTraces;     /* no of traces lost */
    spinlock_t                      ArraySpin ;                      /* data access spin lock */
    struct workqueue_struct *       workQ;          /* workq to execute actual trace buffer set. to avoid driver preemtion  & prio inv */
    unsigned char                   data[ERROR_ARRAY_MAX_DATA]; /* byte buffer to store the actual traces */
};

struct error_array_entry_workQ
{
struct work_struct  work;
unsigned int            ID;
unsigned int            uiData[ENTRY_MAX_DATA_SIZE];
unsigned int            uiDataSize;
unsigned int            ts_mili;
unsigned int            options;
};          /* work queue working parametters */

static struct  error_array          ErrorArray;
static volatile unsigned short      logFilterLevel_min  =   LOG_LEVEL_DEBUG-1;
static volatile unsigned short      logFilterLevel_max  =   0xFFFFU;

static void trace_insertErrorArray_wq(struct work_struct *work);

/* code below */

/**
* @brief      Gets current configuration of the trace module, including activated modules and log level.
* @param[in]  value   value of filter
* @param[in]  pos     position
* @return     -1 or value
*/
int LVDS_TRACE_getValue(unsigned int value, int pos)
{
    if((pos >= 0 ) && (pos < MAX_NO_LVTR_FILTERS))
    {
        LVDS_TRACE_refreshCurrentFilter(pos);
    }

    switch (value)
    {
    case LOG_GET_USE_RING_BUFFER:
        return ENABLE_RING_BUFFER;
    case LOG_GET_USE_STATIC_ARRAY:
        return ENABLE_STATIC_ARRAY;
    case LOG_GET_LEVEL_MIN:
        return logFilterLevel_min;
    case LOG_GET_LEVEL_MAX:
        return logFilterLevel_max;
    default:
        break;
    }

    return -1;
}


/**
* @brief  Install LVDS trace module
* @param  none
* @return 0 on success, -1 in case of failure
*/
int LVDS_TRACE_Install(void)
{

static volatile bool bTraceInit = false;
static char alloc_RingCache[RING_SIZE]={0};
mutex_init( & gLVTRMutex);

   if (false == bTraceInit)
   {
        memset(&ErrorArray,0,sizeof(struct error_array));
        memset(&TraceRngBuf,0,sizeof(struct circ_buf));

        TraceRngBuf.buf = alloc_RingCache;


        ErrorArray.workQ = create_workqueue("lvds_trace_q");
        if ( NULL == ErrorArray.workQ)
        {
            return -EPERM ;
        }


        spin_lock_init(&RingSpin);
        spin_lock_init(&ErrorArray.ArraySpin);

        gLVTRFilters[0] = 0xFFFF0200U;
        LVDS_setNumberOfActiveFilters(1);

        bTraceInit = true;

   }
return 0;
}


/**
* @brief Remove LVDS trace module
* @param none
* @return none
*/
void LVDS_TRACE_Remove(void)
{
    if (NULL != ErrorArray.workQ)
    {
       flush_workqueue( ErrorArray.workQ );
       destroy_workqueue( ErrorArray.workQ );
       ErrorArray.workQ = NULL;
    }

}


/**
* @brief     Insert entry into ErrorArray from work queue.
* @param[in] work   current work queue
* @return    none
*/
static void trace_insertErrorArray_wq(struct work_struct *work)
{

struct error_array_entry *ArrayEntry;

struct error_array_entry_workQ *workQ = (struct error_array_entry_workQ *)work;
int i;


    ArrayEntry  = (struct error_array_entry*)(ErrorArray.data + workQ->ID * sizeof(struct error_array_entry));

    spin_lock(&ErrorArray.ArraySpin);

        /* copy from workq allocated cache to log & trace cache */
    ArrayEntry->timestamp = workQ->ts_mili;

    /* remove the touch  */
    ArrayEntry->counter =   ArrayEntry->counter & LOG_ARRAY_TOUCH_INV;

    ArrayEntry->counter ++;
    if ( ArrayEntry->counter >= LOG_ARRAY_TOUCH )
{ ArrayEntry->counter = 1; }    /* value can be maximum 2^31 */

    for (i=0;i<(workQ->uiDataSize/sizeof(unsigned int))+((workQ->uiDataSize & (sizeof(unsigned int) - 1))>0) ;i++)
    {

        /*apply rotation here */
        if  ( ( (workQ->options) & LOG_BIG_ENDIAN_MASK) > i*sizeof(unsigned int)  )
        {
            ArrayEntry->data[i]=   cpu_to_be32(workQ->uiData[i]);
        }
        else
        {
            ArrayEntry->data[i]=workQ->uiData[i];
        }
    }

    /* add 0 filled padding  */
    for (i=(workQ->uiDataSize/sizeof(unsigned int))+((workQ->uiDataSize & (sizeof(unsigned int) - 1))>0);i<ENTRY_MAX_DATA_SIZE;i++)
    {
            ArrayEntry->data[i]=0;
    }
    spin_unlock(&ErrorArray.ArraySpin);

    kfree( (void *)work ); /* multithreading is  supported. (free cache)*/

}


/**
* @brief      Adds and work entry to current work queue
* @param[in]  uiTimeStamp  entry timestamp
* @param[in]  localID      entry ID
* @param[in]  localData    entry data
* @param[in]  uiDataSize   entry data size
* @param[in]  uiOptions    entry options
* @return     0 in case of success, error code otherwise
*/
int LVDS_TRACE_ErrorArray(unsigned int uiTimeStamp,unsigned int localID,const unsigned int* localData, unsigned int uiDataSize,unsigned int uiOptions)
{

struct error_array_entry_workQ* workQ = NULL;

    if (localID > ERROR_ARRAY_MAX_ERRORS)
    {
        return -EINVAL;
    }

    if (uiDataSize > (ENTRY_MAX_DATA_SIZE * sizeof(unsigned int)))
    {
        return -EINVAL;
    }

    if (NULL == localData)
    {
        return -EINVAL;
    }

        workQ = (struct error_array_entry_workQ *)kmalloc(sizeof(struct error_array_entry_workQ), GFP_ATOMIC);  /* multithreading is  supported*/
    if (likely(workQ))
    {
        INIT_WORK( (struct work_struct *)workQ, &trace_insertErrorArray_wq );
        /*copy user data into work queue allocated cache */
        workQ->ID = localID;
        workQ->uiDataSize = uiDataSize;
        workQ->ts_mili = uiTimeStamp;
        workQ->options = uiOptions;
        memcpy(workQ->uiData,localData,uiDataSize);

    /* send job to the kernel workq thread */
        return (queue_work( ErrorArray.workQ, (struct work_struct *)workQ ) == false);
    }
    else
    {
        ErrorArray.lostTraces++;
    }

return -EBUSY;
}


/**
* @brief      Gets ErrorArray.
* @param[in]  pParam   a buffer, an ring entry
* @return     0 in case of success, error code otherwise
*/
int ioctlGetErrorArray(void* pParam)
{
int array_index=0;
int i;
unsigned int value[sizeof(struct error_array_entry)/sizeof(unsigned int)]={0};

if (NULL == pParam)
{
    return  -EINVAL;
}
else /* retrieve data */
{
    do
    {
        spin_lock(&ErrorArray.ArraySpin);

        for (i=0;i<sizeof(struct error_array_entry)/sizeof(unsigned int);i++)
        {
            value[i] = *(unsigned int*)(void*)&ErrorArray.data[array_index+ i * sizeof(unsigned int)];
        }

        spin_unlock(&ErrorArray.ArraySpin);

        if( 0 != copy_to_user( ((char*)pParam)+ array_index,  value,sizeof(struct error_array_entry)))
        {
            return -EFAULT;
        }

        array_index += sizeof(struct error_array_entry);

        if(array_index > (sizeof(ErrorArray.data) - sizeof(struct error_array_entry)))
        {
            array_index = 0;
        }

    }while(array_index != 0);

}

return array_index;
}


/**
* @brief       Gets the number of lost traces.
* @param[out]  plostTraces lost traces
* @return      0 in case of success, error code otherwise
*/
int ioctlGetErrorArrayLogFailure(const unsigned int* plostTraces)
{
int iRetVal =  -EINVAL;

if (plostTraces  != NULL)
{
    if( 0 != put_user(ErrorArray.lostTraces,plostTraces))
    {
        iRetVal = -EFAULT;
    }
    else
    {
        iRetVal = 0;
    }
}

return iRetVal;
}


/**
* @brief      Activate Trace module.
* @param[in]  pLevel log level
* @return     0 in case of success, error code otherwise
*/
int ioctlActivateTraceModule(const unsigned int* pLevel)
{
int iRetVal =  -EINVAL;
unsigned int cache = 0;

if (pLevel  != NULL)
{
    if( 0 != get_user(cache,pLevel))
    {
        return -EFAULT;
    }
    else
    {
        iRetVal = 0;
    }
    switch(cache)
    {
    case 1:
        ENABLE_RING_BUFFER  = false;
        ENABLE_STATIC_ARRAY = false;
        break;

    case 2:
        ENABLE_RING_BUFFER  = true;
        ENABLE_STATIC_ARRAY = false;
        break;

    case 3:
        ENABLE_RING_BUFFER  = false;
        ENABLE_STATIC_ARRAY = true;
        break;

    case 4:
        ENABLE_RING_BUFFER  = true;
        ENABLE_STATIC_ARRAY = true;
        break;

    default:
        iRetVal = -ESPIPE;
    break;
    }
}

return iRetVal;
}


/**
* @brief       Clears ring buffer.
* @param[out]  ringSize   the rize of the ring buffer
* @return      0 in case of success, error code otherwise
*/
int ioctlClearRingBuffer(const unsigned int* ringSize)
{
    spin_lock(&RingSpin);
    TraceRngBuf.head = 0;
    TraceRngBuf.tail = 0;
    spin_unlock(&RingSpin);

    if( 0 != put_user(RING_SIZE,ringSize))
    {
        return -EFAULT;
    }

    return 0;
}

/*add one ring entry  */

#define LVDS_TRACE_RINGENTRY_HEADER       0
#define LVDS_TRACE_RINGENTRY_TS           1
#define LVDS_TRACE_RINGENTRY_DATA         2

unsigned int getLogLevel(int filter)
{
	unsigned int outputLevel = LOG_LEVEL_DLT_ERROR;

	if (filter < LOG_LEVEL_DEBUG)
	{
		outputLevel = LOG_LEVEL_DLT_VERBOSE;
	}
	else if ( filter <  LOG_LEVEL_WARNING)
	{
		outputLevel = LOG_LEVEL_DLT_INFO;
	}
	else if (filter < LOG_LEVEL_ERROR )
	{
		outputLevel = LOG_LEVEL_DLT_WARN;
	}

	return outputLevel;
}

/**
* @brief      Adds one ring buffer entry.
* @param[in]  uiTimeStamp  entry timestamp
* @param[in]  localID      entry ID
* @param[in]  localData    entry data
* @param[in]  uiDataSize   entry data size
* @param[in]  options      entry options
* @return     0 in case of success, error code otherwise
*/
int LVDS_AddRingBufferEntry(unsigned int uiTimeStamp,unsigned int localID, int filter, const unsigned int* localData, unsigned int uiDataSize,unsigned int options)
{

    if (localID > ERROR_ARRAY_MAX_ERRORS)
    {
        return -EINVAL;
    }

    if (uiDataSize > ENTRY_MAX_DATA_SIZE* sizeof(unsigned int))
    {
        return -EINVAL;
    }

    if (NULL == localData)
    {
        return -EINVAL;
    }

       /* add the entry in ring buffer*/
    {
        unsigned int tmpRingEntry[ sizeof(struct ring_entry)/sizeof(unsigned int) ]={0,0,0,0,0,0};
        int idx;
        unsigned int logLevel = getLogLevel(filter);

        /* Ring Entry Header: BEDABID1 */
        /* | 0xB | 0xE | 0xD |     |     |     |     |     |
           <-- header ->      <sz A><sz B><DLT><--- ID ----->

        sz A = number of bytes to be interpretted as ASCII chars
        sz B = number of bytes to rotate
		DLT  = logging level for DLT
        */


        tmpRingEntry[LVDS_TRACE_RINGENTRY_HEADER] =   localID & LOG_HEADER_MASK_INV;
        tmpRingEntry[LVDS_TRACE_RINGENTRY_HEADER] |=  LOG_HEADER;
        tmpRingEntry[LVDS_TRACE_RINGENTRY_HEADER] |=  ((logLevel << 8 ) & LOG_VERBOSITY_LEVEL);

        if ( (options & LOG_ASCII_MASK) > 0 )     /* set ascii size */
        {
            tmpRingEntry[LVDS_TRACE_RINGENTRY_HEADER]  |= ( ( options & LOG_ASCII_MASK)  >> 4) << 16  ;  /* size of ascii*/
        }
        if ( (options & LOG_BIG_ENDIAN_MASK) > 0 )  /* set big endian size */
        {
            tmpRingEntry[LVDS_TRACE_RINGENTRY_HEADER] |=  ( options & LOG_BIG_ENDIAN_MASK )   << 12 ;/* size of big endian*/
        }

        /*copy timestamp*/
         tmpRingEntry[LVDS_TRACE_RINGENTRY_TS] = uiTimeStamp;

        /* copy entry data. implicit padding ensured by tmpRingEntry definition (from uiDataSize to  sizeof(struct ring_entry) )*/
        memcpy(tmpRingEntry + LVDS_TRACE_RINGENTRY_DATA  , localData,  uiDataSize);

        /* apply endianess conversion little to big for each required group of 4 bytes*/
        for(idx = 0; idx < ENTRY_MAX_DATA_SIZE; idx++ )
        {
            if( (options & LOG_BIG_ENDIAN_MASK) > idx * sizeof(unsigned int) )
            {
                tmpRingEntry[LVDS_TRACE_RINGENTRY_DATA + idx]  = cpu_to_be32(tmpRingEntry[LVDS_TRACE_RINGENTRY_DATA + idx]  );
            }
        }

              /* copy the temporary buffer in lvds trace ring buffer int by int*/
         spin_lock(&RingSpin); /* the consumer takes only a complete trace. partial traces are not conumed */
             for(idx = 0; idx < sizeof(struct ring_entry) / sizeof(unsigned int); idx++)
             {
                *(unsigned int*)&TraceRngBuf.buf[TraceRngBuf.head]   =  tmpRingEntry[idx];

                TraceRngBuf.head = (TraceRngBuf.head + sizeof(unsigned int)) & (RING_SIZE-1) ; /* copy chunks of 4 bytes */

                    if ( TraceRngBuf.head == TraceRngBuf.tail )
                    {
                        TraceRngBuf.tail = (TraceRngBuf.tail + sizeof(unsigned int))  & (RING_SIZE-1) ;
                    }
             }
         spin_unlock(&RingSpin);

    }
return 0;
}


/**
* @brief      Gets one ring buffer entry and returns remaining bytes to be taken
* @param[in]  pParam   a buffer, an ring entry
* @return     number of remaining bytes to be taken, error code otherwise
*/
int ioctlGetRingBufferBytes(void *pParam) /* param is a buffer an ring entry */
{
int iRetVal = -1;
int i;
unsigned int value[sizeof(struct ring_entry) / sizeof(unsigned int)] = {0,0,0,0,0,0};

    if (NULL == pParam)
    {
        iRetVal = -EINVAL;
    }
    else /* retrieve data */
    {
    spin_lock(&RingSpin);
    iRetVal = CIRC_CNT(TraceRngBuf.head,TraceRngBuf.tail,RING_SIZE);
    if (likely(iRetVal >= sizeof(struct ring_entry)))
    {
        for (i=0;i<sizeof(struct ring_entry)/sizeof(unsigned int);i++)
        {
                value[i] = *(unsigned int*)&TraceRngBuf.buf[TraceRngBuf.tail];
                TraceRngBuf.tail = (TraceRngBuf.tail + sizeof(unsigned int))  & (RING_SIZE-1) ;
        }
    }
    else
    {
        for (i=0;i<iRetVal/sizeof(unsigned int);i++)
        {
            value[i] = *(unsigned int*)&TraceRngBuf.buf[TraceRngBuf.tail];
            TraceRngBuf.tail = (TraceRngBuf.tail + sizeof(unsigned int))  & (RING_SIZE-1) ;
        }
    }
    spin_unlock(&RingSpin);



    if (iRetVal >= sizeof(struct ring_entry) )
    {
        if ( 0 != copy_to_user( pParam,  value,sizeof(struct ring_entry)) )
        {
            iRetVal = -EFAULT;
        }
    }
    else if (iRetVal>=sizeof(unsigned int))
    {
        if ( 0 != copy_to_user( pParam,  value,iRetVal) )
        {
             iRetVal = -ESPIPE;
        }
    }
}

return iRetVal;
}


/**
* @brief      Refreshes the current log filter
* @param[in]  pos   position
* @return     none
*/
void LVDS_TRACE_refreshCurrentFilter(unsigned int pos)
{
    logFilterLevel_min = gLVTRFilters[pos] & 0x0000FFFFU;
    logFilterLevel_max = (gLVTRFilters[pos] & 0xFFFF0000U)>>16;
}

/**
* @brief   Locks LVTR mutex
* @param   none
* @return  none
*/
void LVDS_lock_trace(void)
{
    mutex_lock( & gLVTRMutex);
}


/**
* @brief   Unlocks LVTR mutex
* @param   none
* @return  none
*/
void LVDS_unlock_trace(void)
{
    mutex_unlock( & gLVTRMutex);
}


/**
* @brief   Gets LVTR filters array
* @param   none
* @return  LVTR filters array
*/
unsigned int * LVDS_getFilters(void)
{
    return gLVTRFilters;
}


/**
* @brief   Gets the number of LVTR active filters.
* @param   none
* @return  number of LVTR active filters
*/
unsigned int LVDS_getNumberOfActiveFilters(void)
{
    return gActiveLVTRFilters;
}

/**
* @brief      Sets the number of LVTR active filters.
* @param[in]  no   number of filters
* @return     none
*/
void LVDS_setNumberOfActiveFilters(unsigned int no)
{
    gActiveLVTRFilters = no;
}

/**
* @brief      Creates a buffer from text and integers.
* @param[in]  text   formated string
* @param[in]  p1     one integer
* @return     returns a pointer to a 16 bytes zone of text used in DLT logging
*/
unsigned int* makeLog16_12_4(unsigned char* text,unsigned int p1)
{
    *(unsigned int*)&text[12]=p1;
    return (unsigned int*) text;
}


/**
* @brief      Creates a buffer from text and integers.
* @param[in]  text  formated string
* @param[in]  p1    first integer
* @param[in]  p2    second integer
* @return     returns a pointer to a 16 bytes zone of text used in DLT logging
*/
unsigned int* makeLog16_8_8(unsigned char* text,unsigned int p1,unsigned int p2)
{
    *(unsigned int*)&text[8]    =p1;
    *(unsigned int*)&text[12]   =p2;
    return (unsigned int*) text;
}

/**
* @brief      Creates a buffer from text and integers.
* @param[in]  text  formated string
* @param[in]  p1    first integer
* @param[in]  p2    second integer
* @param[in]  p2	third integer
* @return     returns a pointer to a 16 bytes zone of text used in DLT logging
*/
unsigned int* makeLog16_4_12(unsigned char* text,unsigned int p1,unsigned int p2,unsigned int p3)
{
	*(unsigned int*)&text[4]	=p1;
    *(unsigned int*)&text[8]    =p2;
    *(unsigned int*)&text[12]   =p3;
    return (unsigned int*) text;
}

/**
* @brief      Creates a buffer which contains 4 integers.
* @param[in]  text  formated string
* @param[in]  p1    first integer
* @param[in]  p2    second integer
* @param[in]  p3    third integer
* @param[in]  p4    fourth integer
* @return     returns a pointer to a 16 bytes zone of formated text used in DLT logging
*/
unsigned int* makeLog16_FourIntegers(unsigned char* text,unsigned int p1,unsigned int p2, unsigned int p3, unsigned int p4)
{
    *(unsigned int*)&text[0]    =p1;
    *(unsigned int*)&text[4]    =p2;
    *(unsigned int*)&text[8]    =p3;
    *(unsigned int*)&text[12]   =p4;
    return (unsigned int*) text;
}

