/*
 * Hydra drivers -- UART HIF driver (UART management).
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
 *
 *
 * This is platform linux file. This is lower edge of the HIF driver which acts as line discipline driver.
 * The functions here can only call platform specific calls for UART functions.
 *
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
 */
#include "uart_hif.h"
#define TTY_RECV_ROOM 65536



/* Device context for any uart hif */
struct hydra_hif_driver hydra_uart_hif_data = {
	"hydra_hif_uart",
	HYDRA_HIF_TYPE_UART,
	uart_hif_entry,
	uart_hif_exit,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
};

/**
 * writer thread
 *
 * @param in_data uart hif context
 *
 * @return void
 */
void writer_thread(void *in_data)
{
	int                   no_written;

#ifdef DEBUG_UART_TRACE
	int                   i;
#endif
	uint32_t              current_no_bytes;
	struct hydra_uart_hif *this_hif = NULL;
	struct tty_struct     *tty = NULL;
	tx_block_t            *txb = NULL;

	if(NULL!=in_data)
	{

		this_hif = (struct hydra_uart_hif *)in_data;
		tty = this_hif->tty;
		txb = (tx_block_t *)this_hif->tx_block;
	}

	if (in_data == NULL || this_hif == NULL || tty == NULL || txb == NULL) {
		os_trace_err("Writer thread parameter incorrect. UART HIF will exit and not function\n");
		return;
	}

	while (!kthread_should_stop()) {
		while ((atomic_read(&txb->UART0_TX_numbers) == 0) && (this_hif->writer_thread_running))
			wait_event_interruptible(txb->tx_ready,
						 ((atomic_read(&txb->UART0_TX_numbers)) ||
						  (!this_hif->writer_thread_running)));

		current_no_bytes = atomic_read(&txb->UART0_TX_numbers);
#ifdef DEBUG_SERIAL
		os_trace_info(PPRE "writer_thread: current_no_bytes = %d",
			      current_no_bytes);
#endif
		if (current_no_bytes > 0) {
			if (current_no_bytes + txb->UART0_TX_out_PTR > QUEUE_SIZE)
				current_no_bytes = QUEUE_SIZE - txb->UART0_TX_out_PTR;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 10)
			no_written = tty->ops->write(tty, &this_hif->tx_uart_queue[txb->UART0_TX_out_PTR], current_no_bytes);
#else
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 0)
			no_written = tty->driver->write(tty, 0,
							&this_hif->tx_uart_queue[txb->UART0_TX_out_PTR],
							current_no_bytes);
#else
			no_written = tty->driver.write(tty, 0,
						       &this_hif->tx_uart_queue[txb->UART0_TX_out_PTR],
						       current_no_bytes);

#endif
#endif
			if (no_written > 0) {
#ifdef DEBUG_UART_TRACE
				os_trace_info("UART TX:<TX>");
				for (i = 0; i < current_no_bytes; i++)
					os_trace_info("0x%x ", (unsigned int)(unsigned char)this_hif->tx_uart_queue[txb->UART0_TX_out_PTR + i]);
				os_trace_info("<\\TX>\n");
#endif
				txb->UART0_TX_out_PTR += no_written;
				if (txb->UART0_TX_out_PTR >= QUEUE_SIZE)
					txb->UART0_TX_out_PTR = 0;
			} else
				no_written = 0;
			atomic_sub(no_written, &txb->UART0_TX_numbers);
		}
	}
}

/**
 * reader thread
 *
 * @param in_data uart hif context
 *
 * @return void
 */
void reader_thread(void *in_data)
{
	unsigned char         *data;
	int                   no_bytes;
	int                   bytes_to_copy;
	int                   idx;
	int                   missing;
	struct sk_buff        *skb;
	unsigned              bytesConsumed;
	int                   noOfBytes;
	struct tty_struct     *local_tty = NULL;
	static unsigned int   UART0_RX_in_PTR;
	static unsigned int   UART0_RX_out_PTR;
	static atomic_t       UART0_RX_numbers;
	struct hydra_uart_hif *this_hif = NULL;
	read_queue_t          *read_queue = NULL;
	struct hci_uart       *hu = NULL;
#ifndef DRV_BCSP_SPLIT
	os_int_status_t istate;
#endif

	if(NULL!=in_data)
	{

		this_hif = (struct hydra_uart_hif *)in_data;
		read_queue = (read_queue_t *)this_hif->rx_isr_queue;
		local_tty = (struct tty_struct *)this_hif->tty;
		hu = local_tty->disc_data;
	}

	if (this_hif == NULL || local_tty == NULL || read_queue == NULL || hu == NULL ) {
		os_trace_err("Read thread parameter incorrect. UART HIF will not function\n");
		return;
	}
	while (!kthread_should_stop() /*this_hif->reader_thread_running*/) {
		while ((atomic_read(&read_queue->count) == 0) && (this_hif->reader_thread_running))
			if (wait_event_interruptible(read_queue->wait,
						     ((atomic_read(&read_queue->count) > 0) ||
						      (!this_hif->reader_thread_running))))
				break;
		if (this_hif->reader_thread_running && (atomic_read(&read_queue->count) > 0)) {
			spin_lock(&hu->rx_lock);
			skb = skb_dequeue(&read_queue->fifo);
			data = skb->data;
			no_bytes = skb->len;
			atomic_dec(&read_queue->count);
			missing = no_bytes;
			idx = 0;
			while (missing) {
				bytes_to_copy = missing;
				if (bytes_to_copy + UART0_RX_in_PTR > QUEUE_SIZE)
					bytes_to_copy = QUEUE_SIZE - UART0_RX_in_PTR;
				/* Copy to queue */
				memcpy(&this_hif->rx_uart_queue[UART0_RX_in_PTR], &data[idx],
				       bytes_to_copy);
				UART0_RX_in_PTR += bytes_to_copy;
				missing -= bytes_to_copy;
				idx += bytes_to_copy;
				if (UART0_RX_in_PTR >= QUEUE_SIZE)
					UART0_RX_in_PTR = 0;
			}
			atomic_add(no_bytes, &UART0_RX_numbers);
			kfree_skb(skb);
label:
			noOfBytes = atomic_read(&UART0_RX_numbers);
			if (noOfBytes > MAX_BYTES_TO_TRANSPORT)
				noOfBytes = MAX_BYTES_TO_TRANSPORT;
			if (noOfBytes > (QUEUE_SIZE - UART0_RX_out_PTR))
				noOfBytes = (QUEUE_SIZE - UART0_RX_out_PTR);
			spin_unlock(&hu->rx_lock);
#ifdef DRV_BCSP_SPLIT
			bytesConsumed = this_hif->proto->RxBytesDeliver(&this_hif->rx_uart_queue[UART0_RX_out_PTR],noOfBytes, this_hif->CsrUartInstanceData);
#else
			/* Protect the reader thread and enqueue thread from simultaneous TX */
			os_spinlock_lock_intsave(&this_hif->hif->lock, &istate);
			bytesConsumed = csrAbcspUartBytesDeliver(&this_hif->rx_uart_queue[UART0_RX_out_PTR], noOfBytes, (void *)&this_hif->CsrAbcspInstanceData);
			os_spinlock_unlock_intrestore(&this_hif->hif->lock, &istate);
#endif
			spin_lock(&hu->rx_lock);
			UART0_RX_out_PTR = UART0_RX_out_PTR + bytesConsumed;
			if (UART0_RX_out_PTR >= QUEUE_SIZE)
				UART0_RX_out_PTR = 0x00; /* Buffer start from beginning*/
			atomic_sub(bytesConsumed, &UART0_RX_numbers);
			if (atomic_read(&UART0_RX_numbers) > 0)
				goto label;
			spin_unlock(&hu->rx_lock);
		}
	}
	this_hif->reader_thread_running = false;
}

/**
 * Start the UART connection
 *
 * @param uart context structure
 *
 * @return true on success false on failure
 */
bool UartDrv_Start(struct hydra_uart_hif *this_hif)
{
	read_queue_t *read_queue = (read_queue_t *)this_hif->rx_isr_queue;
	tx_block_t   *txb;

	os_trace_info("%s", __func__);

	skb_queue_head_init(&read_queue->fifo);
	atomic_set(&read_queue->count, 0);

	init_waitqueue_head(&read_queue->wait);

	txb = os_alloc(sizeof(tx_block_t));
	if (txb) {
		txb->UART0_TX_in_PTR = 0;
		txb->UART0_TX_out_PTR = 0;

		atomic_set(&txb->UART0_TX_numbers, 0);
		init_waitqueue_head(&txb->tx_ready);

		this_hif->tx_block = txb;
		return true;
	}

	return false;
}

/**
 * Stop the UART.
 *
 * @param this_hif uart context structure
 *
 * @return nothing
 */
void UartDrv_Stop(struct hydra_uart_hif *this_hif)
{
	read_queue_t *read_queue = NULL;
	tx_block_t   *txb = NULL;

	os_trace_info("%s", __func__);
	if (this_hif) {
		read_queue = (read_queue_t *)this_hif->rx_isr_queue;
		txb = (tx_block_t *)this_hif->tx_block;
		if (this_hif->reader_thread_running) {
			this_hif->reader_thread_running = false;
			os_thread_stop(&this_hif->read_thread, 0);
			wake_up_interruptible(&read_queue->wait);
		}
		if (this_hif->writer_thread_running) {
			this_hif->writer_thread_running = false;
			os_thread_stop(&this_hif->write_thread, 0);
			wake_up_interruptible(&txb->tx_ready);
		}
		if (this_hif->tx_block) {
			os_free(this_hif->tx_block);
			this_hif->tx_block = NULL;
		}
	}
	return;
}

/**
 * Rx poll thread starter
 *
 * @param uart context structure
 *
 * @return success 0 or failure non-0
 */
int UartDrv_StartReader(struct hydra_uart_hif *this_hif)
{
	int ret;

	os_trace_info("%s", __func__);
	os_trace_dbg("UARTHIF:BEFORE CREATING THREAD");

	ret = os_thread_create(&(this_hif->read_thread), "reader", reader_thread, (void *)this_hif);
	this_hif->reader_thread_running = true;
	ret = os_thread_create(&(this_hif->write_thread), "writer", writer_thread, (void *)this_hif);
	this_hif->writer_thread_running = true;

	os_trace_dbg("UARTHIF:THREAD CREATE RETURN = %d", ret);

	return 0;
}

/**
 * Configure UART connection
 *
 * @param this_hif -  uart context structure
 *
 * @param data - configuration data as defined in common.h for UART HIF
 *
 * @return true on success false on failure
 */
bool UartDrv_Configure(struct hydra_uart_hif *this_hif, struct uart_hif_config_data *data)
{
	struct hci_uart   *hu;
	struct tty_struct *local_tty;
	tty_node          *ttyptr = NULL;

	os_trace_info("%s", __func__);
	if (data->ctl_code == IOCTL_UHIF_NAME_OF_THE_PORT)
		if (this_hif->hif_drv) {
			ttyptr = this_hif->hif_drv->driver_data;
			while (ttyptr != NULL) {
				if (ttyptr->in_use == 0) {
					this_hif->tty = ttyptr->tty;
					local_tty = (struct tty_struct *)this_hif->tty;
					hu = local_tty->disc_data;
					hu->hif = this_hif;
					ttyptr->in_use = 1;
					ttyptr->uart_hif = this_hif;
					break;
				} else
					ttyptr = ttyptr->next;
			}
		}
	return true;
}

/**  hci_uart_tty_open()
 *
 *  Called when the line discipline is changed to N_HCI_HYDRA
 *
 *  @param tty -struct tty
 */
static int hci_uart_tty_open(struct tty_struct *tty)
{
	struct hci_uart *hu = (void *)tty->disc_data;
	int             result = 0;
	tty_node        *ttynodeptr = NULL;
	tty_node        *backptr = NULL;
	tty_node        *ttynode = os_alloc(sizeof(tty_node));

	if (ttynode == NULL)
		return -1;
	ttynode->tty = tty;
	ttynode->in_use = 0;
	ttynode->next = NULL;
	os_trace_dbg("tty %p", tty);

	if (hu) {
		os_free(ttynode);
		return -EEXIST;
	}
	if (tty->ops->write == NULL) {
		os_free(ttynode);
		return -EOPNOTSUPP;
	}
	hu = kzalloc(sizeof(struct hci_uart), GFP_KERNEL);
	if (!hu) {
		os_trace_err("Can't allocate control structure");
		os_free(ttynode);
		return -ENFILE;
	}
	tty->disc_data = hu;
	hu->tty = tty;
	tty->receive_room = TTY_RECV_ROOM;
	spin_lock_init(&hu->rx_lock);

	/* Flush any pending characters in the driver and line discipline. */

	/* Note don't use ldisc_ref here as the
	 * open path is before the ldisc is referencable */
	ttynodeptr = hydra_uart_hif_data.driver_data;
	if (ttynodeptr == NULL)
		hydra_uart_hif_data.driver_data = ttynode;
	else {
		while (ttynodeptr != NULL) {
			backptr = ttynodeptr;
			ttynodeptr = ttynodeptr->next;
		}
		backptr->next = ttynode;
	}
	if (tty->ldisc->ops->flush_buffer)
		tty->ldisc->ops->flush_buffer(tty);
	tty_driver_flush_buffer(tty);
	result = hydra_hif_driver_register(&hydra_uart_hif_data);
	if (result == 0 || result == -16) { /* Success or already exists */
		os_trace_info("UART HIF LINE DISCIPLINE DRIVER REGISTERED WITH HYDRA FRAMEWORK");
		return 0;
	}
	return -EAGAIN;
}

/** hci_uart_tty_close()
 *
 * Called when the line discipline is changed to something
 * else, the tty is closed, or the tty detects a hangup.
 *
 * @param tty- struct tty
 *
 * @return void
 */
static void hci_uart_tty_close(struct tty_struct *tty)
{
	tty_node *ttyptr, *todel = NULL;

	/* Release tty registration of line discipline */
	os_trace_info("%s for %p", __func__, tty);
	ttyptr = hydra_uart_hif_data.driver_data;
	if (ttyptr != NULL) {
		while (ttyptr != NULL) {
			todel = ttyptr;
			ttyptr = ttyptr->next;
			hydra_uart_hif_data.driver_data = ttyptr;
			UartDrv_Stop(todel->uart_hif);
			os_free(todel);
			break;
		}
		if (ttyptr == NULL) {
			hydra_hif_driver_unregister(&hydra_uart_hif_data);
			os_trace_info("Unregistered from hydra");
		}
	}
	/* how to obtain "hif"?
	 * hydra_hif_unref(hif); */

	os_trace_info("tty %p", tty);
	if (tty->ldisc->ops->flush_buffer)
		tty->ldisc->ops->flush_buffer(tty);
	tty_driver_flush_buffer(tty);


	/* Detach from the tty */
	tty->disc_data = NULL;
}

/** hci_uart_tty_wakeup()
 *
 * Callback for transmit wakeup. Called when low level
 * device driver can accept more send data.
 *
 * @param  tty    pointer to associated tty instance data
 *
 * @return Value:    None
 */
static void hci_uart_tty_wakeup(struct tty_struct *tty)
{
	os_trace_info("%s ", __func__);

	clear_bit(TTY_DO_WRITE_WAKEUP, &tty->flags);
}

/* hci_uart_tty_receive()
 *
 * Called by tty low level driver when receive data is
 * available.
 *
 * @param  tty          pointer to tty isntance data
 * @param  data         pointer to received data
 * @param  flags        pointer to flags for data
 * @param  count        count of received data in bytes
 *
 * @return None
 */
static void hci_uart_tty_receive(struct tty_struct *tty, const u8 *data, char *flags, int count)
{
	struct sk_buff        *skb;
	struct hci_uart       *hu = (void *)tty->disc_data;
	struct hydra_uart_hif *this_hif = (struct hydra_uart_hif *)hu->hif;

#ifdef DEBUG_UART_TRACE
	int                   i = 0;
#endif
	read_queue_t          *read_queue = NULL;

	if (this_hif == NULL || this_hif->reader_thread_running == false) {
		os_trace_info("hci_uart_tty_receive: warning, dismiss data and return");
		return;
	}
	read_queue = (read_queue_t *)this_hif->rx_isr_queue;
	skb = alloc_skb(count, GFP_ATOMIC);
#ifdef DEBUG_UART_TRACE
	os_trace_info("UART RX:<RX>");
	for (i = 0; i < count; i++)
		os_trace_info("0x%x ", data[i]);
	os_trace_info("<\\RX>\n");
#endif
	if (skb != NULL) {
		memcpy(skb_put(skb, count), data, count);

		skb_queue_tail(&read_queue->fifo, skb);
		atomic_inc(&read_queue->count);

		wake_up_interruptible(&read_queue->wait);
	}
}


/* hci_uart_tty_ioctl()
 *
 * Process IOCTL system call for the tty device.
 *
 * @parma tty        pointer to tty instance data
 * @param file       pointer to open file object for device
 * @param cmd        IOCTL command code
 * @param arg        argument for IOCTL call (cmd dependent)
 *
 * @return  Command dependent
 */
static int hci_uart_tty_ioctl(struct tty_struct *tty, struct file *file,
			      unsigned int cmd, unsigned long arg)
{
	struct hci_uart *hu = (void *)tty->disc_data;
	int             err = 0;

	os_trace_info("%s ", __func__);
	os_trace_info("");
	/* Verify the status of the device */
	if (!hu)
		return -EBADF;
	switch (cmd) {
	case HCIUARTSETPROTO:
		if (1 /*!test_and_set_bit(HCI_UART_PROTO_SET, &hu->flags)*/)
			os_trace_dbg("Defaulting this IOCTL = UARTSETPROTO");

		else
			return -EBUSY;
		break;
	default:
		err = n_tty_ioctl_helper(tty, file, cmd, arg);
		break;
	}
	;
	return err;
}

/*
 * We don't provide read/write/poll interface for user space.
 */
static ssize_t hci_uart_tty_read(struct tty_struct *tty, struct file *file,
				 unsigned char __user *buf, size_t nr)
{
	os_trace_info("%s ", __func__);
	return 0;
}

static ssize_t hci_uart_tty_write(struct tty_struct *tty, struct file *file,
				  const unsigned char *data, size_t count)
{
	os_trace_info("%s ", __func__);
	return 0;
}

static unsigned int hci_uart_tty_poll(struct tty_struct *tty,
				      struct file *filp, poll_table *wait)
{
	os_trace_info("%s ", __func__);
	return 0;
}

/**
 * Exit from hydra framework
 *
 * @param hif_drv hydra_hif_driver context of the hydra framework
 *
 * @return Nothing
 */
void uart_hif_exit(struct hydra_hif_driver *hif_drv)
{
	struct hydra_hif      *hif = NULL;
	struct hydra_uart_hif *uhif;
	tty_node              *ttyptr = NULL;

	os_trace_info("%s", __func__);
	if (hif_drv)
		hif = hif_drv->hif;
	if (hif)
		if (hif->drv_data) {
			uhif = (struct hydra_uart_hif *)hif->drv_data;
			ttyptr = uhif->hif_drv->driver_data;
			while (ttyptr != NULL && ttyptr->in_use == 1) {
				if (uhif == ttyptr->uart_hif) {
					ttyptr->in_use = 0;
					ttyptr->uart_hif = NULL;
					os_trace_info("uart hif: %p IN USE = 0", ttyptr->tty);
					break;
				}
				ttyptr = ttyptr->next;
			}
			os_trace_info("uart hif: Freeing up UHIF");
			os_free(uhif->rx_isr_queue);
			os_free(uhif);
			hif->drv_data = NULL;
              hydra_hif_del_secondary(hif);
		}
	return;
}

/**
 * Entry function for hydra framework.
 *
 * @param hif_drv hydra_hif_driver context (secondary hif addition is requested prior to this function)
 *
 * @return 0 on success non-0 on failure
 */
int uart_hif_entry(struct hydra_hif_driver *hif_drv)
{
	struct hydra_uart_hif *uhif = NULL;
	struct hydra_hif      *hif = hif_drv->hif;
	int                   ret = -1;
	read_queue_t          *read_queue_rx = NULL;

	os_trace_info("%s", __func__);
	uhif = os_alloc(sizeof(struct hydra_uart_hif));
	if (uhif != NULL && hif != NULL) {
		read_queue_rx = os_alloc(sizeof(read_queue_t));
		if (read_queue_rx == NULL)
		{
			os_free(uhif);
			return ret;
		}
		uhif->rx_isr_queue = read_queue_rx;
		uhif->reader_thread_running = false;

		/* Set up functions for hydra callbacks */
		uhif->hif = hif;
		uhif->hif_drv = hif_drv;
		hif->setup = uart_hif_setup;
		hif->shutdown = uart_hif_shutdown;
		hif->map_q = uart_hif_map_q;
		hif->unmap_q = uart_hif_unmap_q;
		hif->create_child = hydra_hif_create_child;
		hif->destroy_child = hydra_hif_destroy_child;
		hif->drv_data = uhif;

		ret = hydra_hif_add_secondary(hif, hif->chip);
		if (ret == 0) {
			os_trace_info("UARTHIF:HYDRA REGISTRATION SUCCESSFUL");
			return ret;
		}
		hydra_hif_unref(hif);
		os_free(read_queue_rx);
		os_free(uhif);
	}
	else if (uhif != NULL)
		os_free(uhif);
	return ret;
}

/**
 * Perform a single Tx transaction.
 *
 * @param this_hif      - UART HIF context
 *
 * @param thedata       - buffer
 *
 * @param len           - size of the buffer
 *
 * @param bytes_Written - bytes written/read
 *
 * @return Return true/false (asynchronous)
 */
bool UartDrv_Tx(const char *thedata, unsigned len, unsigned *bytes_written, struct hydra_uart_hif *this_hif)
{
#ifdef USE_NO_QUEUE
	struct tty_struct *tty = (struct tty_struct *)this_hif->tty;
	*bytes_written = tty->ops->write(tty, thedata, len);
#else
	tx_block_t        *txb = (tx_block_t *)this_hif->tx_block;
	*bytes_written = 0;
	if (len > (QUEUE_SIZE - atomic_read(&txb->UART0_TX_numbers)))
		return false;
	*bytes_written = len;
	while (len--) {
		this_hif->tx_uart_queue[txb->UART0_TX_in_PTR++] = *thedata++;
		if (txb->UART0_TX_in_PTR >= QUEUE_SIZE)
			txb->UART0_TX_in_PTR = 0;
	}
	atomic_add((*bytes_written), &txb->UART0_TX_numbers);
	if (this_hif->writer_thread_running)
		wake_up_interruptible(&txb->tx_ready);
#endif
	return true;
}

static int __init hci_uart_init(void)
{
	static struct tty_ldisc_ops hci_uart_ldisc;
	int                         err;

	os_trace_info("%s", __func__);
	os_trace_info("HCI UART driver ver %s", VERSION);

	/* Register the tty discipline */

	memset(&hci_uart_ldisc, 0, sizeof(hci_uart_ldisc));
	hci_uart_ldisc.magic            = TTY_LDISC_MAGIC;
	hci_uart_ldisc.name             = N_HCI_STR_HYDRA;
	hci_uart_ldisc.open             = hci_uart_tty_open;
	hci_uart_ldisc.close            = hci_uart_tty_close;
	hci_uart_ldisc.read             = hci_uart_tty_read;
	hci_uart_ldisc.write            = hci_uart_tty_write;
	hci_uart_ldisc.ioctl            = hci_uart_tty_ioctl;
	hci_uart_ldisc.poll             = hci_uart_tty_poll;
	hci_uart_ldisc.receive_buf      = hci_uart_tty_receive;
	hci_uart_ldisc.write_wakeup     = hci_uart_tty_wakeup;
	hci_uart_ldisc.owner            = THIS_MODULE;

	err = tty_register_ldisc(N_HCI_HYDRA, &hci_uart_ldisc);
	if (err) {
		os_trace_err("HCI line discipline registration failed. (%d)", err);
		return err;
	}

	return 0;
	err = tty_unregister_ldisc(N_HCI_HYDRA);
	if (err)
		os_trace_err("Can't unregister HCI line discipline (%d)", err);
	return err;
}

static void __exit hci_uart_exit(void)
{
	int      err;
	tty_node *todel, *ttyptr;

	ttyptr = hydra_uart_hif_data.driver_data;
	while (ttyptr != NULL) {
		todel = ttyptr;
		ttyptr = ttyptr->next;
		os_free(todel);
	}
	err = tty_unregister_ldisc(N_HCI_HYDRA);
	if (err)
		os_trace_err("Can't unregister HCI line discipline (%d)", err);
}

module_init(hci_uart_init);
module_exit(hci_uart_exit);

MODULE_AUTHOR("Qualcomm Technologies International, Ltd.");
MODULE_DESCRIPTION("Bluetooth HYDRA UART driver ver " VERSION);
MODULE_VERSION(VERSION);
MODULE_LICENSE("Dual BSD/GPL");
MODULE_ALIAS_LDISC(N_HCI_HYDRA);
