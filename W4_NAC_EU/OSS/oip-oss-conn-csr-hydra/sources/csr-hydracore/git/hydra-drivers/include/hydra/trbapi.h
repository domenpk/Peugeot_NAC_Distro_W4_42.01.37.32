/******************************************************************************
 *
 *  Filename    :    trbapi.h
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
 *
 *  Description :    This file contains all the apis defined for Transaction
 *                  Bride driver stack
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted (subject to the limitations in the disclaimer
 * below) provided that the following conditions are met:
 *    * Redistributions of source code must retain the above copyright notice,
 *      this list of conditions and the following disclaimer.
 *    * Redistributions in binary form must reproduce the above copyright
 *      notice, this list of conditions and the following disclaimer in the
 *      documentation and/or other materials provided with the distribution.

 * NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY
 * THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
 * CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING,
 * BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
 * ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 ******************************************************************************/

#ifndef TRB_API_H
#define TRB_API_H

#define TRB_API_TYPEDEF typedef

/*****************************Data type definitions***************************/
#ifndef HYD_STATUS
#define HYD_STATUS uint32_t
#endif

#ifndef IN
#define IN
#endif

#ifndef OUT
#define OUT
#endif

#ifndef IN_OUT
#define IN_OUT
#endif

#define TRB_FRAME_SIZE                (0x60)
#define TRB_FRAME_SIZE_IN_BYTES       (TRB_FRAME_SIZE / 8)

/*trb_user_id is the unique ID given to each TRB user.*/
/*This will be the reference for all future calls*/
TRB_API_TYPEDEF size_t *trb_user_id;


/* TRB status error code definition table*/

#define TRB_STATUS_SUCCESS                ((HYD_STATUS)0x00000000L)
#define TRB_STATUS_GEN_FAILURE            ((HYD_STATUS)0xC0000001L)
#define TRB_STATUS_INSUFFICENT_RESOURCE   ((HYD_STATUS)0xC0000002L)
#define TRB_STATUS_DEVICE_DISCONNECT      ((HYD_STATUS)0xC0000003L)
#define TRB_STATUS_CANCELLED              ((HYD_STATUS)0xC0000004L)

/*this code will grow durign development stage*/


/*****************************Structure definitions***************************/

TRB_API_TYPEDEF struct _TRB_BUFF {
	uint8_t frame[TRB_FRAME_SIZE_IN_BYTES]; /*This is a TRB frame structure*/
} TRB_BUFF, *PTRB_BUFF;


TRB_API_TYPEDEF struct _TRB_FRAME {
	uint32_t  no_of_frames;
	PTRB_BUFF pbuffer;
} TRB_FRAME, *PTRB_FRAME;


TRB_API_TYPEDEF struct _TRB_FRAME_RW {
	uint32_t   no_of_frames;
	uint32_t   no_of_frames_processed;
	PTRB_BUFF  pbuffer;
	void       *uif_context; /* used only by linux driver.This context is used by user if when mux notifies user if by calling trb_write_status_cb. */
	HYD_STATUS hyd_status;
} TRB_FRAME_RW, *PTRB_FRAME_RW;

struct trb_device {
	int      (*send_transactions)(struct trb_device *trb_device, TRB_FRAME_RW *frames, uint32_t num_frames); /*to dispatch TRB to a bridge driver*/
	uint32_t mux_dev_index;
	void     *brdgdrv_ctxt;
	void     *mux_ctxt_root;
	/* more */
};

TRB_API_TYPEDEF struct _TRB_FILTER {
	void *filter;
} TRB_FILTER, *PTRB_FILTER;

/*****************************Function declarations***************************/

/*
 * Windows :
 * All trb apis will be named callback objects in windows. Plese refer MSDN
 * for further details of named callback objects
 *
 * Linux:
 * In Linux, all trb apis will be exposed through EXPORT_SYMBOL
 */


/********************Callback Functions *******************************/


/******************************************************************************
 * Function name :    trb_write_status_cb
 * Parameters    :
 *                   status - refer to HYD_STATUS
 * Return Value  :    None
 * Description   :    Mux calls User IF or HIF with trb pointer and the dispatch status
 *                   when a device is disconnected then MUX will set status as
 *                   device disconnected for all TRB's for that device queued
 *                   by both User IF and MUX
 ******************************************************************************/
TRB_API_TYPEDEF void (*trb_write_status_cb)(void *brdgdrv_ctxt, void *ptr_to_trbbuffer, HYD_STATUS status);


/******************************************************************************
 * Function name :    trb_read_status
 * Parameters    :    filter - pointer to the filter registered.
 *                   read_buffer - pointer to read buffer which holds read data.
 *                   status - refer to HYD_STATUS
 * Return Value  :    None
 * Description   :    Used to notify user IF and HIF about read status.
 *                    Device disconnect is also notified through this
 ******************************************************************************/
TRB_API_TYPEDEF void (*trb_read_status_cb)(HYD_STATUS status);




/******************************************************************************
 * Function name :    dispatch_cb
 * Parameters    :    Pointer to a trb passed by user IF or HIF Driver
 * Return Value  :    HYD_STATUS - Success or Failure
 * Description   :    Mux Scheduler calls this function when it needs to dispatch a TRB with the trb buffer.
 *                   the status value returned by dispatch_cb indicates the completion of TRB dispatch.
 *                   A failure status means retry for a max of 3 times.This status is to be
 *                   reported to User IF or HIF using a callback exposed by them
 ******************************************************************************/
TRB_API_TYPEDEF HYD_STATUS (*trb_dispatch_cb)(PTRB_BUFF *trb);
/*
 * MUX API's
 */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************
 * Function name :    trb_open
 * Parameters    :    1. trb_user_id - TRB user handle
 *                   2. trb_device - trb device structure
 *
 * Return Value  :    HYD_STATUS  - TRB error code. See the error code table
 * Description   :    This function will open a logical connection to driver and
 *                   will issue a unique ID for that TRB user.HIF driver need to
 *                   query the device information from Mux and then pass it.
 *                   Userspace I/F will get device information from bridge driver.
 ******************************************************************************/
HYD_STATUS trb_open(OUT trb_user_id id_handle, IN struct trb_device *device);


/******************************************************************************
 * Function name :    trb_close
 * Parameters    :    trb_user_id - TRB user handle.
 * Return Value  :    HYD_STATUS  - TRB error code. See the error code table
 * Description   :    This function will close handle opened by TRB_USER
 *                   In case this is not closed, all the handle will be made
 *                   invalid when driver exits
 ******************************************************************************/
HYD_STATUS trb_close(IN trb_user_id id_handle);


/******************************************************************************
 * Function name :    trb_write_request
 * Parameters    :    1. trb_user_id - TRB user handle
 *                   2. trb_frame_rw - Pointer to TRB frame for read and write
 *                   3. Write complete callback
 *
 * Return Value  :    HYD_STATUS    - TRB error code. See the error code table
 * Description   :    TRB user can send multiple TRB frames from this. Frames sent
 *                   will be queued and will return pending once request is queued.
 *                   TRB user needs to wait for completion of this request. Write
 *                   complete callback will be called once the request is sent to
 *                   device successfully.
 ******************************************************************************/
HYD_STATUS trb_write_request(IN trb_user_id id_handle,
			     IN PTRB_FRAME_RW ps_trb_write, trb_write_status_cb fp);


/******************************************************************************
 * Function name :    trb_read_request
 * Parameters    :    1. trb_user_id - TRB user handle
 *                   2. trb_frame_rw - Pointer to TRB frame for read and write
 *                   3. ReadComplete function pointer
 *
 * Return Value  :    HYD_STATUS    - TRB error code. See the error code table
 * Description   :    TRB user will send this function to read the messages coming
 *                   from device.The trb_read return success once the read request
 *                   is valid. Once driver gets the required message, message will
 *                   be copied to buffer given in trb_read and read completion
 *                   callback will be called. This work will be done by userspace
 *                   I/F for application. So application will call ReadFile/read
 *                   and wait for it to get completed asynchronously/ synchronously.
 *                   It will get completed once a valid message is received from device.
 ******************************************************************************/
HYD_STATUS trb_read_request(IN trb_user_id id_handle, IN_OUT PTRB_FRAME_RW ps_trb_read,
			    trb_read_status_cb fp);

/******************************************************************************
 * Function name :
 * Parameters    :   1. trb_user_id - TRB user handle
 *                  2. Is_read will be set to true if trb_read needs to be
 *                   cancelled, false if trb_write has to be canceled
 *                  3.ptrb_buff   - Pointer to TRB buffer
 *
 * Return Value  :    HYD_STATUS   - TRB error code. See the error code table
 * Description   :    This API can be used by TRB user to cancel their write or read
 *                   requests. This can be used if TRB user is exiting. In case
 *                   this request is already processed,this api will return an
 *                   error code. This can be used to cancel the trb_read pending also.
 ******************************************************************************/
HYD_STATUS trb_cancel_request(IN trb_user_id id_handle, bool is_read, IN PTRB_FRAME_RW ps_trb_write);

/******************************************************************************
 * Function name :    trb_add_filter
 * Parameters    :    1. trb_user_id - TRB user handle
 *                   2.filter - a filter which will be used to recongnise the
 *                   message which trb user is interested in.
 *
 * Return Value  :    HYD_STATUS status code
 * Description   :    MTRB user will use this to add a filter. This filter will be
 *                   used to compare received message from device.
 ******************************************************************************/
HYD_STATUS trb_add_filter(IN trb_user_id id_handle, IN PTRB_FILTER filter);


/*
 *  Mux to Bridge Driver
 */

/******************************************************************************
 * Function name :    trb_device_create
 * Parameters    :    trb_device  - TRB device structure
 *
 * Return Value  :    void
 * Description   :    Called by a bridge driver Instance to
 *                   1) to notify MUX about the new bridge driver instance.
 *                   2) to provide MUX with a Fn ptr which will be used by MUX to
 *                   dispatch a TRB to that bridge driver instance.
 ******************************************************************************/
HYD_STATUS trb_device_create(IN struct trb_device *device);


/******************************************************************************
 * Function name :    trb_device_destroy
 * Parameters    :    struct trb_device * - pointer to TRB device that has been
 *                   destroyed
 * Return Value  :    void
 * Description   :    This api will be called when Bridge driver is exiting
 *                  from system. This will unregister the Bridge dirver and
 *                  no more TRBs will be sent to this device
 ******************************************************************************/
void trb_device_destroy(IN struct trb_device *device);
#ifdef __cplusplus
} /* extern "C" */
#endif
/******************************************************************************
 * Function name :    trb_device_msg_recv
 * Parameters    :    1. trb_user_id - TRB user handle
 *                   2.PTRB_BUFF   - Pointer to TRB buffer
 * Return Value  :    HYD_STATUS status code
 * Description   :    This API will be called by bridge driver whenever it receives
 *                   message from device. MUX will first compare the filter and
 *                   see if this is required by HIF and if not it will be passed
 *                   to userspace I/F
 ******************************************************************************/
HYD_STATUS trb_device_msg_recv(struct trb_device *dev, PTRB_BUFF *recv_msg);


/*
 *  Mux to HIF Driver
 */

/******************************************************************************
 * Function name :    trb_hif_query_devices
 * Parameters    :
 *
 * Return Value  :    number of active devices registered with MUX by bridge driver.
 * Description   :    This API will be called by HIF driver to know the number of
 *                   TRB devices present.After this HIF driver can call another
 *                   API to get the information about TRB devices.
 ******************************************************************************/
size_t trb_hif_query_devices(void);


/******************************************************************************
 * Function name :    trb_hif_get_device_info
 * Parameters    :    mux_dev_id - ID of device returned during trb_hif_query_devices
 *
 * Return Value  :    struct trb_device * -  trb device struct asked by the HIF driver.
 * Description   :    The HIF driver will use this trb_device *  during a call to trb_open.
 ******************************************************************************/
struct trb_device *trb_hif_get_device_info(size_t mux_dev_index);

/*
 * Internal functions
 */
size_t alloc_unique_conn_handle(void);
uint32_t alloc_unique_dev_handle(void);

#undef TRB_API_TYPEDEF

#endif
