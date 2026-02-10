/**
 * @file
 *			rtp.h
 * @brief
 *          Header for RTP implementation
 *
 *
 * @par Responsible Developer:
 *          - Marian Postevca
 *          - Continental Cooperation
 * @par Project or Platform:
 *          OVIP
 * @par OS-Version:
 *          Linux
 * @par SW-Package:
 *          Networking
 * @par Bugs:
 *          - none ;-)
 * @note
 *
 * @par Description:
 *
 *
 * @par Module-History (last 10 changes):
 * @verbatim
 *  Date         	Author           		Reason
 *  24.11.2016      Sergiu Leu              (MRNEVSgp#32955) 1.1.15: /dev/vuc_can encrease rx fifo
 *  30.08.2014      George Nechifor         Removed spy fields and added rtp_spy_dump
 *  07.08.2014      George Nechifor         Added rtp_admin_process_sync
 *  10.01.2013		Marian Postevca			Removed stl_transmit group and stl_receive group
 *  30.11.2012   	Marian Postevca  		Take over
 *
 *
 * @endverbatim
 *
 * @par Copyright Notice:
 * @verbatim
 * Copyright (c) Continental AG and subsidiaries 2015.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; version 2 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 * @endverbatim
 * @ingroup <doxygen group>
 */
/** @ingroup <doxygen group> */  /* high level group defined in doxygen.h */

#ifndef _RTP_H
#define _RTP_H

#include <linux/fs.h>
#include <linux/wait.h>
#include <asm/atomic.h>
#include <inc/pqmgr.h>
#include <linux/types.h>
#include <linux/kfifo.h>
#include <inc/conti_config.h>
#include <inc/sharedpool.h>
#include <linux/slab.h>
#include <inc/rtp_mon.h>

#define RTP_DEV_NAME_MAX 20 /* maximum number of characters in a device name */

struct rx_buf {
	struct kfifo 		channel_kfifo;
	unsigned char	 	channel_buffer[CONFIG_CONTI_VUCDEV_RB_SIZE];
    int flag;
};


/*
 * 24/08/2012, prot_id changed to channel_id to be conform of the V2 specification.
 */
struct rtp_device {
    char channel_id;
    char priority;
    struct {
        struct semaphore sem;
        struct list_head list;
        struct rx_buf buf;
        wait_queue_head_t wait_q;
    } rx;
};

/* RTP CORE */
struct pqmgr_group * rtp_get_receive_group( void );
struct pqmgr_group * rtp_get_transmit_group( void );
struct pqmgr_group * rtp_get_pre_transmit_group( void );
unsigned int rtp_priority_generation(const unsigned char frame_control, const unsigned char channel_id);

extern int rtp_init(void);
SHARED_POOL_MAP *rtp_get_msg_pools( void );
extern int rtp_read(struct rtp_device *rtpdev, char *buf, unsigned int len, bool blocking);
extern unsigned int rtp_write( unsigned char *buf, unsigned int len, bool blocking );
extern int rtp_cleanup(void);
extern unsigned long get_frames_sent(void);
extern unsigned long get_retries_sent(void);
extern unsigned long get_time_since_boot(void);

/* RTP REGISTRATION */
extern struct rtp_device* rtp_alloc_device(unsigned int buf_len, char channel_id, char priority, int pq_len);
extern int rtp_add_device_name(char channel_id, const char* name);
extern int rtp_remove_device_name(char channel_id);
extern char * rtp_get_device_name(char channel_id, char * name, size_t name_length);
extern int rtp_get_device_index(char channel_id);
extern int rtp_get_device_info(int index, char *channel_id, char * name, size_t name_length);
extern int is_prot_id_exist(struct rtp_device *rtmp, char channel_id);
extern struct rtp_device* rtp_get_device(char channel_id);
extern int rtp_free_device(char channel_id);

/* RTP_ADMIN */
extern bool rtp_admin_get_sync_state(void);
extern void rtp_admin_set_sending_sync(bool sending_sync );
extern void rtp_admin_process_sync(void);
extern int rtp_admin_start_sync(void);
/* RTP_SPY */
extern void rtp_spy_dump(const char *reason);

#endif

