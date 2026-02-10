/*
 * Hydra driver -- file server layer.
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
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

#ifndef HYDRA_FILE_SERVER_H
#define HYDRA_FILE_SERVER_H

#include <oska/all.h>
#include <oska/list.h>
#include <hydra/mbuf.h>

#include <ftp_prim_8.h>
#include <hydra/isp.h>
#include <hydra/isp_client.h>
/**
 * @addtogroup service
 */
/*@{*/

/*There are 4 variant for picking correct file
  chip version, chip variant, chip revision and efuse.
  Config files can have all combination with and without
  these numbers appended behind the config files.
*/
#define HYDRA_FTP_FILE_COMBINATION (16)
#define HYDRA_CURATOR_ROM_VERSION_A07 (394)

#ifdef __cplusplus
extern "C" {
#endif

typedef enum FILE_TYPE_PERMUTATIONS
{
	COMPLETE,
	NO_EFUSE,
	NO_CHIP_REV,
	NO_CHIP_REV_NO_EFUSE,
	NO_CHIP_VAR,
	NO_CHIP_VAR_NO_EFUSE,
	NO_CHIP_VAR_NO_CHIP_REV,
	NO_CHIP_VAR_NO_CHIP_REV_NO_EFUSE,
	NO_CHIP_VER,
	NO_CHIP_VER_NO_EFUSE,
	NO_CHIP_VER_NO_CHIP_REV,
	NO_CHIP_VER_NO_CHIP_REV_NO_EFUSE,
	NO_CHIP_VER_NO_CHIP_VAR,
	NO_CHIP_VER_NO_CHIP_VAR_NO_EFUSE,
	NO_CHIP_VER_NO_CHIP_VAR_NO_CHIP_REV,
	NO_CHIP_VER_NO_CHIP_VAR_NO_CHIP_REV_NO_EFUSE
}FILE_TYPE_PERMUTATIONS;

struct hydra_session {
    struct os_list_node node;
    uint32_t sid;
    uint8_t cli_addr;
    uint8_t ctrl_port;
	uint8_t             chip_ver;
	uint8_t             chip_var;
	uint8_t             chip_rev;
	uint16_t            efuse_hash;
};

struct hydra_file {
    struct os_list_node node;
    struct hydra_session *ses;
    uint32_t fid;
	void                 *fh;
    uint16_t size;
    uint8_t data_port;
    uint32_t type;
    void *buf_handle;
	uint32_t layer0_request;
};

struct hydra_file_request {
    struct os_list_node node;
    struct hydra_isp_network *network_hdl;
    struct hydra_isp_client *isp_hdl;
    struct hydra_mbuf *mbuf;
};

struct hydra_file_server {
    /* Server thread */
    os_thread_t thread;

    /* Control port info */
    uint8_t srv_addr;
    uint8_t srv_port;
    struct hydra_isp_client isp_hdl;

    /* Request queue */
    struct os_list requests;
    os_event_t event;
    os_mutex_t requests_mutex;

    /* Open sessions and files */
    struct os_list sessions;
    struct os_list files;
    uint32_t last_sid;
    uint32_t last_fid;
};

int hydra_file_server_module_setup(void);
void hydra_file_server_module_shutdown(void);
#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_FILE_SERVER_H */
