/******************************************************************************

* Copyright (c) 2016, The Linux Foundation.
* All rights reserved.
* Redistribution and use in source and binary forms, with or without 
* modification, are permitted (subject to the limitations in the disclaimer 
* below) provided that the following conditions are met : 
*  	Redistributions of source code must retain the above copyright notice,
*	   this list of conditions and the following disclaimer. 
*  	Redistributions in binary form must reproduce the above copyright 
*	   notice, this list of conditions and the following disclaimer in the
*   	   documentation and/or other materials provided with the distribution.
* NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY 
* THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND 
* CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT 
* NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR  
* A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER
* OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, 
* EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, 
* PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
* OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, 
* WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR 
* OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF 
* ADVISED OF THE POSSIBILITY OF SUCH DAMAGE

******************************************************************************/

#include "csr_synergy.h"
#include "csr_wifi_hip_log_text.h"

/**
 * The HIP lib OS abstraction consists of the implementation
 * of the functions in this file. It is part of the porting exercise.
 */
#include "os_linux_priv.h"
#include "unifi_os.h"


/*
 * ---------------------------------------------------------------------------
 *  os_linux_net_data_malloc
 *
 *      Allocate an OS specific net data buffer of "size" bytes.
 *      The bulk_data_slot.os_data_ptr must be initialised to point
 *      to the buffer allocated. The bulk_data_slot.length must be
 *      initialised to the requested size, zero otherwise.
 *      The bulk_data_slot.os_net_buf_ptr can be initialised to
 *      an OS specific pointer to be used in the unifi_net_data_free().
 *
 *
 *  Arguments:
 *      ospriv              Pointer to device private context struct.
 *      bulk_data_slot      Pointer to the bulk data structure to initialise.
 *      size                Size of the buffer to be allocated.
 *
 *  Returns:
 *      CSR_RESULT_SUCCESS on success, CSR_RESULT_FAILURE otherwise.
 * ---------------------------------------------------------------------------
 */
CsrResult os_linux_net_data_malloc(void *ospriv, CsrWifiHipBulkDataDesc *bulk_data_slot, unsigned int size)
{
    struct sk_buff *skb;
    os_linux_priv_t *priv = (os_linux_priv_t *) ospriv;
    int rounded_length;

    if (priv->sdio_block_size == 0)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: os_linux_net_data_malloc: Invalid SDIO block size\n", priv ? priv->instance : 0));
        return CSR_RESULT_FAILURE;
    }

    rounded_length = (size + priv->sdio_block_size - 1) & ~(priv->sdio_block_size - 1);

    /*
     * (ETH_HLEN + 2) bytes tailroom for header manipulation
     * CSR_WIFI_ALIGN_BYTES bytes headroom for alignment manipulation
     */
    skb = dev_alloc_skb(rounded_length + 2 + ETH_HLEN + CSR_WIFI_ALIGN_BYTES);
    if (!skb)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF,
                               "unifi : alloc_skb failed.\n"));
        bulk_data_slot->os_net_buf_ptr = NULL;
        bulk_data_slot->net_buf_length = 0;
        bulk_data_slot->os_data_ptr = NULL;
        bulk_data_slot->data_length = 0;
        return CSR_RESULT_FAILURE;
    }

    bulk_data_slot->os_net_buf_ptr = (const void *) skb;
    bulk_data_slot->net_buf_length = rounded_length + 2 + ETH_HLEN + CSR_WIFI_ALIGN_BYTES;
    bulk_data_slot->os_data_ptr = (CsrUint8 *) skb->data;
    bulk_data_slot->data_length = size;

    return CSR_RESULT_SUCCESS;
} /*  os_linux_net_data_malloc() */

/*
 * ---------------------------------------------------------------------------
 *  os_linux_net_data_free
 *
 *      Free an OS specific net data buffer.
 *      The bulk_data_slot.length must be initialised to 0.
 *
 *
 *  Arguments:
 *      ospriv              Pointer to device private context struct.
 *      bulk_data_slot      Pointer to the bulk data structure that
 *                          holds the data to be freed.
 *
 *  Returns:
 *      None.
 * ---------------------------------------------------------------------------
 */
void os_linux_net_data_free(void *ospriv, CsrWifiHipBulkDataDesc *bulk_data_slot)
{
    struct sk_buff *skb;

    skb = (struct sk_buff *) bulk_data_slot->os_net_buf_ptr;
    if (!skb || !bulk_data_slot->data_length)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                               "unifi%d: os_linux_net_data_free: socket buffer pointer is 0x%p (0x%p) or length=%d\n",
                               ospriv ? ((os_linux_priv_t *) ospriv)->instance : 0, skb, bulk_data_slot->os_data_ptr,
                               bulk_data_slot->data_length));
        return;
    }
    dev_kfree_skb(skb);

    bulk_data_slot->net_buf_length = 0;
    bulk_data_slot->data_length = 0;
    bulk_data_slot->os_data_ptr = NULL;
    bulk_data_slot->os_net_buf_ptr = NULL;

}
CsrResult os_linux_net_data_push(void *ospriv, CsrWifiHipBulkDataDesc *bd, CsrUint32 len)
{
    struct sk_buff *skb;
    skb = (struct sk_buff *) bd->os_net_buf_ptr;
    if (!skb)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                               "os_linux_net_data_align: got NULL skb \n"));
        return CSR_RESULT_FAILURE;
    }
    
    bd->os_data_ptr -= len; /* skb_push(skb, len); */
    bd->data_length += len;
    return CSR_RESULT_SUCCESS;

}

CsrResult os_linux_net_data_pull(void *ospriv, CsrWifiHipBulkDataDesc *bd, CsrUint32 len)
{
    struct sk_buff *skb;
    skb = (struct sk_buff *) bd->os_net_buf_ptr;
    if (!skb)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                               "os_linux_net_data_align: got NULL skb \n"));
        return CSR_RESULT_FAILURE;
    }

    bd->os_data_ptr += len; /* skb_pull(skb, len); */
    bd->data_length -= len;
    return CSR_RESULT_SUCCESS;
}
CsrResult os_linux_net_data_align(void *ospriv, CsrWifiHipBulkDataDesc *bd, CsrUint32 header_len, CsrUint32 align_head, CsrUint32 align_tail)
{
    struct sk_buff *skb;
    skb = (struct sk_buff *) bd->os_net_buf_ptr;
    if (!skb)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                               "os_linux_net_data_align: got NULL skb \n"));
        return CSR_RESULT_FAILURE;
    }

    if ((skb_headroom(skb) < (header_len + align_head)) || (skb_tailroom(skb) < (align_tail + 4)))
    {
        struct sk_buff *skb_tmp;

        CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG5,
                            "copy protected frame for alignment [headroom-%d, tailroom-%d]\n",
                            skb_headroom(skb), skb_tailroom(skb)));
        skb_tmp = skb_copy_expand(skb, (header_len + align_head), (align_tail + 4), GFP_KERNEL);

        if (!skb_tmp)
        {
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                                   "unable to allocate new buffer for protected frame alignment\n"));
            return CSR_RESULT_FAILURE;
        }

        kfree_skb(skb);
        skb = skb_tmp;
        bd->os_net_buf_ptr = (void *) skb;
    }

    /*
     * Prepend 8 bytes of space.
    */
    bd->os_data_ptr = skb_push(skb, align_head);
    memset(bd->os_data_ptr, 0xfd, align_head);

    /*
     * Append 8 bytes of space.
     */
    memset(skb_put(skb, align_tail), 0xfe, align_tail);
    bd->data_length = skb->len;
    bd->data_length += header_len;
    bd->os_data_ptr = skb_push(skb, header_len);

    return CSR_RESULT_SUCCESS;
}

/*
 * ---------------------------------------------------------------------------
 *  os_linux_net_data_free_all
 *
 *      Free all the OS specific net data buffers provided in a bulkdata set.
 *
 *
 *  Arguments:
 *      ospriv              Pointer to device private context struct.
 *      bulk_data           Pointer to the bulk data structure that
 *                          holds the data to be freed.
 *
 *  Returns:
 *      None.
 * ---------------------------------------------------------------------------
 */
void os_linux_net_data_free_all(void *ospriv, CsrWifiHipBulkDataParam *bulk_data)
{
    int i;
    struct sk_buff *skb;
    CSR_UNUSED(ospriv);

    for (i = 0; i < CSR_WIFI_HIP_MAX_DATA_REFERENCES; i++)
    {
        skb = (struct sk_buff *) bulk_data->d[i].os_net_buf_ptr;
        if (skb)
        {
            dev_kfree_skb(skb);
        }

        bulk_data->d[i].net_buf_length = 0;
        bulk_data->d[i].data_length = 0;
        bulk_data->d[i].os_data_ptr = NULL;
        bulk_data->d[i].os_net_buf_ptr = NULL;

    }
}

#ifdef ANDROID_TIMESTAMP
static volatile unsigned int printk_cpu = UINT_MAX;
char tbuf[30];

char *print_time(void)
{
    unsigned long long t;
    unsigned long nanosec_rem;

    t = cpu_clock(printk_cpu);
    nanosec_rem = do_div(t, 1000000000);
    sprintf(tbuf, "[%5lu.%06lu] ",
            (unsigned long) t,
            nanosec_rem / 1000);

    return tbuf;
}

#endif


/*
 * ---------------------------------------------------------------------------
 *
 *      Debugging support.
 *
 * ---------------------------------------------------------------------------
 */

#ifdef UNIFI_DEBUG
#endif /* UNIFI_DEBUG */
/* ---------------------------------------------------------------------------
 *                              - End -
 * ------------------------------------------------------------------------- */
