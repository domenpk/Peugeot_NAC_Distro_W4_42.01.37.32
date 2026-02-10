/*
 * Hydra drivers -- file layer (for Linux).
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

#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/slab.h>
#include <linux/types.h>
#include <linux/errno.h>
#include <linux/sched.h>
#include <linux/poll.h>
#include <linux/skbuff.h>

#include <linux/firmware.h>

#include <oska/trace.h>
#include <hydra/service.h>
#include <hydra/file_server.h>
#include <hydra/file.h>
#include <hydra/patch_macro.h>
#include <hydra/config_macro.h>

void get_config_file_name_by_index(void *buf, CsrFilenameConfig *filename_config_ptr, struct hydra_session *ses,uint8_t index);
void get_patch_file_name_by_index(void *buf, CsrFilenamePatch *filename_patch_ptr, struct hydra_session *ses,uint8_t index);


#ifdef HYDRA_FTP_FW_SUBDIRECTORY
#warning "HYDRA_FTP_FW_SUBDIRECTORY is no longer supported"
#endif

struct fw_buf {
	const struct firmware *fw;
	size_t                offset;
};


void get_config_file_name_by_index(void *buf, CsrFilenameConfig *filename_config_ptr, struct hydra_session *ses,uint8_t index)
{
	switch(index)
	{
		case COMPLETE:
			FILENAME_CONFIG_PRINT_COMPLETE(buf, filename_config_ptr, ses);
			break;
		case NO_EFUSE:
			FILENAME_CONFIG_PRINT_NO_EFUSE(buf, filename_config_ptr, ses);
			break;
		case NO_CHIP_REV:
			FILENAME_CONFIG_PRINT_NO_CHIP_REV(buf, filename_config_ptr, ses);
				break;
		case NO_CHIP_REV_NO_EFUSE:
			FILENAME_CONFIG_PRINT_NO_CHIP_REV_NO_EFUSE(buf, filename_config_ptr, ses);
				break;
		case NO_CHIP_VAR:
			FILENAME_CONFIG_PRINT_NO_CHIP_VAR(buf, filename_config_ptr, ses);
				break;
		case NO_CHIP_VAR_NO_EFUSE:
			FILENAME_CONFIG_PRINT_NO_CHIP_VAR_NO_EFUSE(buf, filename_config_ptr, ses);
				break;
		case NO_CHIP_VAR_NO_CHIP_REV:
			FILENAME_CONFIG_PRINT_NO_CHIP_VAR_NO_CHIP_REV(buf, filename_config_ptr, ses);
				break;
		case NO_CHIP_VAR_NO_CHIP_REV_NO_EFUSE:
			FILENAME_CONFIG_PRINT_NO_CHIP_VAR_NO_CHIP_REV_NO_EFUSE(buf, filename_config_ptr, ses);
				break;
		case NO_CHIP_VER:
			FILENAME_CONFIG_PRINT_NO_CHIP_VER(buf, filename_config_ptr, ses);
				break;
		case NO_CHIP_VER_NO_EFUSE:
			FILENAME_CONFIG_PRINT_NO_CHIP_VER_NO_EFUSE(buf, filename_config_ptr, ses);
				break;
		case NO_CHIP_VER_NO_CHIP_REV:
			FILENAME_CONFIG_PRINT_NO_CHIP_VER_NO_CHIP_REV(buf, filename_config_ptr, ses);
				break;
		case NO_CHIP_VER_NO_CHIP_REV_NO_EFUSE:
			FILENAME_CONFIG_PRINT_NO_CHIP_VER_NO_CHIP_REV_NO_EFUSE(buf, filename_config_ptr, ses);
				break;
		case NO_CHIP_VER_NO_CHIP_VAR:
			FILENAME_CONFIG_PRINT_NO_CHIP_VER_NO_CHIP_VAR(buf, filename_config_ptr, ses);
				break;
		case NO_CHIP_VER_NO_CHIP_VAR_NO_EFUSE:
			FILENAME_CONFIG_PRINT_NO_CHIP_VER_NO_CHIP_VAR_NO_EFUSE(buf, filename_config_ptr, ses);
				break;
		case NO_CHIP_VER_NO_CHIP_VAR_NO_CHIP_REV:
			FILENAME_CONFIG_PRINT_NO_CHIP_VER_NO_CHIP_VAR_NO_CHIP_REV(buf, filename_config_ptr, ses);
				break;
		case NO_CHIP_VER_NO_CHIP_VAR_NO_CHIP_REV_NO_EFUSE:
			FILENAME_CONFIG_PRINT_NO_CHIP_VER_NO_CHIP_VAR_NO_CHIP_REV_NO_EFUSE(buf, filename_config_ptr, ses);
				break;
	}
}

void get_patch_file_name_by_index(void *buf, CsrFilenamePatch *filename_patch_ptr, struct hydra_session *ses,uint8_t index)
{
	if(filename_patch_ptr->fw_version)
	{
		switch(index)
		{
			case COMPLETE:
				FILENAME_PATCH_PRINT_COMPLETE(buf, filename_patch_ptr, ses);
				break;
			case NO_EFUSE:
				FILENAME_PATCH_PRINT_NO_EFUSE(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_REV:
				FILENAME_PATCH_PRINT_NO_CHIP_REV(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_REV_NO_EFUSE:
				FILENAME_PATCH_PRINT_NO_CHIP_REV_NO_EFUSE(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VAR:
				FILENAME_PATCH_PRINT_NO_CHIP_VAR(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VAR_NO_EFUSE:
				FILENAME_PATCH_PRINT_NO_CHIP_VAR_NO_EFUSE(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VAR_NO_CHIP_REV:
				FILENAME_PATCH_PRINT_NO_CHIP_VAR_NO_CHIP_REV(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VAR_NO_CHIP_REV_NO_EFUSE:
				FILENAME_PATCH_PRINT_NO_CHIP_VAR_NO_CHIP_REV_NO_EFUSE(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VER:
				FILENAME_PATCH_PRINT_NO_CHIP_VER(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VER_NO_EFUSE:
				FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_EFUSE(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VER_NO_CHIP_REV:
				FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_REV(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VER_NO_CHIP_REV_NO_EFUSE:
				FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_REV_NO_EFUSE(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VER_NO_CHIP_VAR:
				FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_VAR(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VER_NO_CHIP_VAR_NO_EFUSE:
				FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_VAR_NO_EFUSE(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VER_NO_CHIP_VAR_NO_CHIP_REV:
				FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_VAR_NO_CHIP_REV(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VER_NO_CHIP_VAR_NO_CHIP_REV_NO_EFUSE:
				FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_VAR_NO_CHIP_REV_NO_EFUSE(buf, filename_patch_ptr, ses);
				break;
		}
	}
	else
	{/*firmware version is WILDCARD now*/
		switch(index)
		{
			case COMPLETE:
				FILENAME_PATCH_PRINT_COMPLETE(buf, filename_patch_ptr, ses);
				break;
			case NO_EFUSE:
				FILENAME_PATCH_PRINT_NO_EFUSE_X(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_REV:
				FILENAME_PATCH_PRINT_NO_CHIP_REV_X(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_REV_NO_EFUSE:
				FILENAME_PATCH_PRINT_NO_CHIP_REV_NO_EFUSE_X(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VAR:
				FILENAME_PATCH_PRINT_NO_CHIP_VAR_X(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VAR_NO_EFUSE:
				FILENAME_PATCH_PRINT_NO_CHIP_VAR_NO_EFUSE_X(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VAR_NO_CHIP_REV:
				FILENAME_PATCH_PRINT_NO_CHIP_VAR_NO_CHIP_REV_X(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VAR_NO_CHIP_REV_NO_EFUSE:
				FILENAME_PATCH_PRINT_NO_CHIP_VAR_NO_CHIP_REV_NO_EFUSE_X(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VER:
				FILENAME_PATCH_PRINT_NO_CHIP_VER_X(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VER_NO_EFUSE:
				FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_EFUSE_X(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VER_NO_CHIP_REV:
				FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_REV_X(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VER_NO_CHIP_REV_NO_EFUSE:
				FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_REV_NO_EFUSE_X(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VER_NO_CHIP_VAR:
				FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_VAR_X(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VER_NO_CHIP_VAR_NO_EFUSE:
				FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_VAR_NO_EFUSE_X(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VER_NO_CHIP_VAR_NO_CHIP_REV:
				FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_VAR_NO_CHIP_REV_X(buf, filename_patch_ptr, ses);
				break;
			case NO_CHIP_VER_NO_CHIP_VAR_NO_CHIP_REV_NO_EFUSE:
				FILENAME_PATCH_PRINT_NO_CHIP_VER_NO_CHIP_VAR_NO_CHIP_REV_NO_EFUSE_X(buf, filename_patch_ptr, ses);
				break;
		}
	}
}

void *hydra_file_open(const struct hydra_service *curator, const void *name,
		      size_t *size)
{
	struct fw_buf *buf = NULL;
	int           ret;
	char          *file_name = (char *)name;
	char          fw_path[HYDRA_FTP_MAX_FILENAME_LEN];
	char          *fw_subdir;
	struct file *file;
	char path[512];

	hydra_fs_trace("%s", __func__);

	buf = os_alloc(sizeof(*buf));
	if (buf == NULL) {
		os_trace_err("%s alloc fail\n", __func__);
		goto out;
	}
	snprintf(path, 512, "/lib/firmware/%s",(char*) name);
	fw_subdir = curator->fw_subdir;
	file = filp_open(path, O_RDONLY, 0);
        if (IS_ERR(file)) {
		os_free((void *)buf);
		return NULL;
	}


	scnprintf(fw_path, sizeof(fw_path), "%s%s%s",
		(fw_subdir != NULL ? fw_subdir : ""), (fw_subdir != NULL ? "/" : ""), file_name);

	ret = request_firmware(&buf->fw, fw_path, curator->hif->os_device);
	if (ret == 0) {
		os_trace_info("firmware request file: %s size: %zu", fw_path,
			      buf->fw->size);
		*size = buf->fw->size;
		buf->offset = 0;
	} else {
		os_trace_err(
			"firmware request failed, file: %s, error code: %d",
			fw_path, ret);
		os_free((void *)buf);
		buf = NULL;
		*size = 0;
	}
out:
	return buf;
}
void *hydra_file_patch_open(const struct hydra_service *curator,
			    CsrFilenamePatch filename_patch, size_t *size, struct hydra_session *ses)
{
	char name[HYDRA_FTP_MAX_FILENAME_LEN];
	uint8_t i=0;
	void *ptr=NULL;
	/* We need to copy the fw filename for ptest as it will not be the default fw filename. Because  */
	/* 'request_firmware', a kernel function, is used in 'hydra_file_open' it is still required that */
	/* the ptest firmware is located in the Linux standard fw directory (usually /lib/firmware).     */
	if (curator->chip->is_ptest) {
		memcpy(name, curator->chip->ptest_filename, HYDRA_FTP_MAX_FILENAME_LEN);
		hydra_fs_trace("ptest filename: %s", name);
		return hydra_file_open(curator, (void *)name, size);
	} else {

		for(i=0;i<HYDRA_FTP_FILE_COMBINATION;i++)
		{
			get_patch_file_name_by_index(name, &filename_patch, ses,i);
			hydra_fs_trace("filename: %s", name);
			if((ptr=hydra_file_open(curator, (void *)name, size)))
			{
				return ptr;/*found highest priority match*/
			}
	        else
           {
                hydra_fs_trace("fileserv:file %s not found", name);
            }
		}
		/*If we are here, we didn't find any file of new format.
		  Check for old format if chip is A07*/
		if((filename_patch.fw_version == HYDRA_CURATOR_ROM_VERSION_A07)|| /*If curator*/
			(curator->chip->is_chip_a07))/*for other subsys, set during curator init*/
		{
			curator->chip->is_chip_a07 = true;
			FILENAME_PATCH_PRINT(name, &filename_patch);
			hydra_fs_trace("fileserv:Chip Is A07,file %s  ", name);
			return hydra_file_open(curator, (void *)name, size);
		}
		hydra_fs_trace("fileserv:Did not find any file finally");
		return NULL;
	}

}

void *hydra_file_config_open(const struct hydra_service *curator,
			     CsrFilenameConfig filename_config, size_t *size,struct hydra_session *ses)
{
	char name[HYDRA_FTP_MAX_FILENAME_LEN];
	uint8_t i=0;
	void *ptr=NULL;

	for(i=0;i<HYDRA_FTP_FILE_COMBINATION;i++)
	{
		get_config_file_name_by_index(name, &filename_config, ses,i);

		hydra_fs_trace("fileserv:Looking for file %s", name);
		if((ptr=hydra_file_open(curator, (void *)name, size)))
		{
			return ptr;/*found highest priority match*/
		}
		else
		{
			hydra_fs_trace("fileserv:file %s not found", name);
		}
	}
	if(curator->chip->is_chip_a07)/*for other subsys, set during curator init*/
	{
		curator->chip->is_chip_a07 = true;
		FILENAME_CONFIG_PRINT(name, &filename_config);
		hydra_fs_trace("fileserv:Chip Is A07,file %s  ", name);
		return hydra_file_open(curator, (void *)name, size);
	}
	return NULL;
}

int16_t hydra_file_read(void *fh, uint16_t len, uint8_t *data)
{
	struct fw_buf *buf = fh;

	hydra_fs_trace("%s", __func__);

	if ((buf->offset + len) > buf->fw->size)
		return -1;

	memcpy(data, (buf->fw->data + buf->offset), len);
	buf->offset += len;

	return len;
}

void hydra_file_close(void *fh)
{
	struct fw_buf *buf = fh;

	hydra_fs_trace("%s", __func__);

	if (buf != NULL) {
		release_firmware(buf->fw);
		os_free(buf);
	}
}
