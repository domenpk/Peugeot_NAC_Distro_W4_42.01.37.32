/*
 * Bus I/O operations.
 *
 * Copyright (c) 2006-2015 The Linux Foundation. All rights reserved.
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
#include <sdioemb/cspi.h>

#include "sdio_internal.h"

#ifdef OS_TRACE_INCLUDE_TMH
#include "sdio_io.tmh"
#endif

/*
 * Maximum number of I/O abort commands to retry when recovering from
 * a failed CMD53.
 */
#define SDIOEMB_IO_ABORT_MAX_RETRIES 10

enum sdio_cmd_direction {
	CMD_WRITE, CMD_READ,
};

static int cmd_status_to_errno(struct sdioemb_cmd *cmd)
{
	enum sdioemb_cmd_status status = cmd->status;

	/* Check error bits in valid R5 responses. */
	if (status == SDIOEMB_CMD_OK
	    && ((cmd->flags & SDIOEMB_CMD_FLAG_RESP_MASK) == SDIOEMB_CMD_FLAG_RESP_R5
		|| (cmd->flags & SDIOEMB_CMD_FLAG_RESP_MASK) == SDIOEMB_CMD_FLAG_RESP_R5B)) {
		if (cmd->sdio.response.r5 & (SDIO_R5_OUT_OF_RANGE | SDIO_R5_FUNCTION_NUMBER))
			return -EINVAL;
		if (cmd->sdio.response.r5 & SDIO_R5_ERROR)
			return -EIO;
	}

	if (status & SDIOEMB_CMD_ERR_TIMEOUT)
		return -ETIMEDOUT;
	if (status & (SDIOEMB_CMD_ERR_CRC | SDIOEMB_CMD_ERR_OTHER))
		return -EIO;
	if (status & SDIOEMB_CMD_ERR_NO_CARD)
		return -ENODEV;
	return 0;
}

static void wait_for_cmd_complete(struct sdioemb_cmd *cmd)
{
	os_event_t *cmd_done = cmd->priv;

	os_event_wait(cmd_done);
	os_event_destroy(cmd_done);
}

static void cmd_callback(struct sdioemb_cmd *cmd)
{
	os_event_t *cmd_done = cmd->priv;

	os_event_raise(cmd_done, 1);
}

static int start_cmd_and_wait(struct sdioemb_dev *fdev, struct sdioemb_cmd *cmd)
{
	os_event_t cmd_done;
	int        ret;

	os_event_init(&cmd_done);

	cmd->callback = cmd_callback;
	cmd->priv     = &cmd_done;

	ret = sdioemb_start_cmd(fdev, cmd);
	if (ret)
		return ret;
	wait_for_cmd_complete(cmd);

	return 0;
}

static int sdio_cmd52(struct sdioemb_dev *fdev, int func, uint32_t addr, uint8_t *data,
		      enum sdio_cmd_direction dir)
{
	struct sdioemb_cmd cmd;
	int                ret;

	cmd.sdio.cmd = 52;
	cmd.sdio.arg = SDIO_CMD52_ARG_FUNC(func) | SDIO_CMD52_ARG_ADDR(addr)
		       | (dir == CMD_WRITE ? SDIO_CMD52_ARG_WRITE | SDIO_CMD52_ARG_DATA(*data) : 0);
	cmd.data  = NULL;
	cmd.flags = SDIOEMB_CMD_FLAG_RESP_R5;

	ret = start_cmd_and_wait(fdev, &cmd);
	if (ret)
		return ret;

	if (cmd.status == SDIOEMB_CMD_OK)
		*data = SDIO_R5_DATA(cmd.sdio.response.r5);
	return cmd_status_to_errno(&cmd);
}

int sdio_io_read8(struct sdioemb_dev *fdev, int func, uint32_t addr, uint8_t *data)
{
	return sdio_cmd52(fdev, func, addr, data, CMD_READ);
}

int sdio_io_read16(struct sdioemb_dev *fdev, int func, uint32_t addr, uint16_t *data)
{
	int     ret;
	uint8_t l, h;

	ret = sdio_cmd52(fdev, func, addr, &l, CMD_READ);
	if (ret < 0)
		return ret;
	ret = sdio_cmd52(fdev, func, addr + 1, &h, CMD_READ);
	if (ret < 0)
		return ret;
	*data = (h << 8) | l;
	return ret;
}

int sdio_io_write8(struct sdioemb_dev *fdev, int func, uint32_t addr, uint8_t data)
{
	return sdio_cmd52(fdev, func, addr, &data, CMD_WRITE);
}

int sdio_io_write16(struct sdioemb_dev *fdev, int func, uint32_t addr, uint16_t data)
{
	uint8_t h, l;
	int     ret;

	h = (data >> 8) & 0xff;
	l = (data >> 0) & 0xff;

	ret = sdio_cmd52(fdev, func, addr + 1, &h, CMD_WRITE);
	if (ret < 0)
		return ret;
	return sdio_cmd52(fdev, func, addr, &l, CMD_WRITE);
}

static void sdio_io_abort(struct sdioemb_dev *fdev, int func)
{
	struct sdioemb_slot      *slot = fdev->priv->slot;
	struct sdioemb_slot_priv *slotp = slot->priv;
	struct sdioemb_cmd       cmd;
	int                      retry;
	int                      ret;

	cmd.sdio.cmd = 52;
	cmd.sdio.arg = SDIO_CMD52_ARG_FUNC(0) | SDIO_CMD52_ARG_ADDR(SDIO_CCCR_IO_ABORT)
		       | SDIO_CMD52_ARG_WRITE | SDIO_CMD52_ARG_DATA(func);
	cmd.data  = NULL;
	cmd.flags = SDIOEMB_CMD_FLAG_RESP_R5 | SDIOEMB_CMD_FLAG_ABORT;

	/*
	 * An I/O Abort cannot be allowed to fail as it may leave the card
	 * in an undefined state that is only recoverable by resetting the
	 * function.  If it does fail, the function is disabled to prevent
	 * the function driver to reading or writing invalid data.
	 */
	for (retry = 0; retry <= SDIOEMB_IO_ABORT_MAX_RETRIES; retry++) {
		ret = start_cmd_and_wait(fdev, &cmd);
		if (ret == 0 && (cmd.status == SDIOEMB_CMD_OK || cmd.status == SDIOEMB_CMD_ERR_NO_CARD))
			return;
		os_sleep_ms(100);
	}
	os_trace_err("%s: disabling F%d (too many I/O abort retries)", slot->name, func);
	sdioemb_disable_function(slotp->functions[func]);
}

static int sdio_cmd53(struct sdioemb_dev *fdev, int func, uint32_t addr, uint8_t *data,
		      size_t len, enum sdio_cmd_direction dir)
{
	struct sdioemb_cmd cmd;
	int                count;
	int                ret;

	if (len >= fdev->blocksize)
		count = len / fdev->blocksize;
	else
		count = len;

	cmd.sdio.cmd = 53;
	cmd.sdio.arg = SDIO_CMD53_ARG_FUNC(func) | SDIO_CMD53_ARG_ADDR(addr) | SDIO_CMD53_ARG_CNT(count)
		       | (dir == CMD_WRITE ? SDIO_CMD53_ARG_WRITE : 0)
		       | (len >= fdev->blocksize ? SDIO_CMD53_ARG_BLK_MODE : 0);
	cmd.data  = data;
	cmd.len   = len;
	cmd.flags = (dir == CMD_READ
		     ? SDIOEMB_CMD_FLAG_RESP_R5 | SDIOEMB_CMD_FLAG_READ
		     : SDIOEMB_CMD_FLAG_RESP_R5B);

	ret = start_cmd_and_wait(fdev, &cmd);
	if (ret)
		return ret;
	/*
	 * If the command completed with an error abort the data transfer
	 * with a write to the I/O Abort register, otherwise the transfer
	 * state of the card and the host is undetermined.
	 */
	if (cmd.status != SDIOEMB_CMD_OK && cmd.status != SDIOEMB_CMD_ERR_NO_CARD)
		sdio_io_abort(fdev, func);

	return cmd_status_to_errno(&cmd);
}

int sdio_io_write(struct sdioemb_dev *fdev, int func, uint32_t addr, const uint8_t *data, size_t len)
{
	int remainder = 0;
	int ret;

	if (len > fdev->blocksize) {
		remainder = len % fdev->blocksize;
		len -= remainder;
	}

	/* The slot drivers won't write to 'data' for a write command so
	 * casting away the const is safe. */
	ret = sdio_cmd53(fdev, func, addr, (uint8_t *)data, len, CMD_WRITE);
	if (!ret && remainder)
		ret = sdio_cmd53(fdev, func, addr, (uint8_t *)data + len, remainder, CMD_WRITE);
	return ret;
}

int sdio_io_read(struct sdioemb_dev *fdev, int func, uint32_t addr, uint8_t *data, size_t len)
{
	int remainder = 0;
	int ret;

	if (len > fdev->blocksize) {
		remainder = len % fdev->blocksize;
		len -= remainder;
	}

	ret = sdio_cmd53(fdev, func, addr, data, len, CMD_READ);
	if (!ret && remainder)
		ret = sdio_cmd53(fdev, func, addr, data + len, remainder, CMD_READ);
	return ret;
}

static int cspi_word(struct sdioemb_dev *fdev, int func, uint32_t addr, uint16_t *word, uint8_t dir)
{
	struct sdioemb_cmd cmd;
	int                ret;

	cmd.cspi.cmd  = dir | CSPI_FUNC(func);
	cmd.cspi.addr = addr;
	cmd.cspi.val  = *word;
	cmd.data  = NULL;
	cmd.flags = SDIOEMB_CMD_FLAG_CSPI;

	ret = start_cmd_and_wait(fdev, &cmd);
	if (ret)
		return ret;
	*word = cmd.cspi.val;
	return cmd_status_to_errno(&cmd);
}

int cspi_io_read8(struct sdioemb_dev *fdev, int func, uint32_t addr, uint8_t *data)
{
	uint16_t word=0;
	int      ret;

	ret = cspi_word(fdev, func, addr, &word, CSPI_READ);
	*data = word & 0xff;
	return ret;
}

int cspi_io_read16(struct sdioemb_dev *fdev, int func, uint32_t addr, uint16_t *data)
{
	return cspi_word(fdev, func, addr, data, CSPI_READ);
}

int cspi_io_write8(struct sdioemb_dev *fdev, int func, uint32_t addr, uint8_t data)
{
	uint16_t word = data;

	return cspi_word(fdev, func, addr, &word, CSPI_WRITE);
}

int cspi_io_write16(struct sdioemb_dev *fdev, int func, uint32_t addr, uint16_t data)
{
	return cspi_word(fdev, func, addr, &data, CSPI_WRITE);
}

static int cspi_burst(struct sdioemb_dev *fdev, int func, uint32_t addr, uint8_t *data, size_t len,
		      uint8_t dir)
{
	struct sdioemb_cmd cmd;
	int                ret;

	cmd.cspi.cmd  = dir | CSPI_BURST | CSPI_FUNC(func);
	cmd.cspi.addr = addr;
	cmd.data      = data;
	cmd.len       = len;
	cmd.flags     = SDIOEMB_CMD_FLAG_CSPI;

	ret = start_cmd_and_wait(fdev, &cmd);
	if (ret)
		return ret;

	return cmd_status_to_errno(&cmd);
}

int cspi_io_read(struct sdioemb_dev *fdev, int func, uint32_t addr, uint8_t *data, size_t len)
{
	return cspi_burst(fdev, func, addr, data, len, CSPI_READ);
}

int cspi_io_write(struct sdioemb_dev *fdev, int func, uint32_t addr, const uint8_t *data, size_t len)
{
	return cspi_burst(fdev, func, addr, (uint8_t *)data, len, CSPI_WRITE);
}


/*
 * The sdio_raw_*() functions bypass the command queues and send the
 * command directly to the slot driver.
 */
static int start_raw_cmd_and_wait(struct sdioemb_slot *slot, struct sdioemb_cmd *cmd)
{
	os_event_t cmd_done;

	os_event_init(&cmd_done);

	cmd->callback = cmd_callback;
	cmd->priv     = &cmd_done;

	slot_start_cmd(slot, cmd);
	wait_for_cmd_complete(cmd);

	return 0;
}


int sdio_raw_cmd(struct sdioemb_slot *slot, uint8_t cmd_id, uint32_t arg, unsigned flags,
		 union sdioemb_response *response)
{
	struct sdioemb_cmd cmd;
	int                ret;

	cmd.sdio.cmd = cmd_id;
	cmd.sdio.arg = arg;
	cmd.data     = NULL;
	cmd.flags    = SDIOEMB_CMD_FLAG_RAW | flags;

	ret = start_raw_cmd_and_wait(slot, &cmd);
	if (ret)
		return ret;

	if (cmd.status == SDIOEMB_CMD_OK)
		*response = cmd.sdio.response;
	return cmd_status_to_errno(&cmd);
}
EXPORT_SYMBOL(sdio_raw_cmd);

int cspi_raw_word_cmd(struct sdioemb_slot *slot, uint8_t cmd_id, uint32_t addr, uint16_t *word)
{
	struct sdioemb_cmd cmd;
	int                ret;

	cmd.cspi.cmd  = cmd_id;
	cmd.cspi.addr = addr;
	cmd.cspi.val  = *word;
	cmd.data      = NULL;
	cmd.flags     = SDIOEMB_CMD_FLAG_RAW | SDIOEMB_CMD_FLAG_CSPI;

	ret = start_raw_cmd_and_wait(slot, &cmd);
	if (ret)
		return ret;
	*word = cmd.cspi.val;
	return cmd_status_to_errno(&cmd);
}


/**
 * Read an 8 bit wide register.
 *
 * @param fdev SDIO function to read from.
 * @param addr register address.
 * @param val  returns the value read.
 *
 * @return 0 on success.
 * @return -EIO if a low-level transport error occurred (e.g., CRC error),
 * @return -ETIMEDOUT if no response was received.
 *
 * @ingroup fdriver
 */
int sdioemb_read8(struct sdioemb_dev *fdev, uint32_t addr, uint8_t *val)
{
	struct sdioemb_slot_priv *slotp = fdev->priv->slot->priv;

	return slotp->io_ops.read8(fdev, fdev->function, addr, val);
}

/**
 * Read a 16 bit wide register.
 *
 * If the physical transport supports native 16 bit accesses (i.e.,
 * CSPI) these are used.  Otherwise, the lower octet is read from
 * \e addr and the the upper octet is read from \e addr + 1.
 *
 * @param fdev SDIO function to read from.
 * @param addr register address.
 * @param val  returns the value read.
 *
 * @return 0 on success.
 * @return -EIO if a low-level transport error occurred (e.g., CRC error),
 * @return -ETIMEDOUT if no response was received.
 *
 * @ingroup fdriver
 */
int sdioemb_read16(struct sdioemb_dev *fdev, uint32_t addr, uint16_t *val)
{
	struct sdioemb_slot_priv *slotp = fdev->priv->slot->priv;

	return slotp->io_ops.read16(fdev, fdev->function, addr, val);
}

/**
 * Write an 8 bit wide register.
 *
 * @param fdev SDIO function to write to.
 * @param addr register address.
 * @param val  value to write.
 *
 * @return 0 on success.
 * @return -EIO if a low-level transport error occurred (e.g., CRC error),
 * @return -ETIMEDOUT if no response was received.
 *
 * @ingroup fdriver
 */
int sdioemb_write8(struct sdioemb_dev *fdev, uint32_t addr, uint8_t val)
{
	struct sdioemb_slot_priv *slotp = fdev->priv->slot->priv;

	return slotp->io_ops.write8(fdev, fdev->function, addr, val);
}

/**
 * Write a 16 bit wide register.
 *
 * If the physical transport supports native 16 bit accesses (i.e.,
 * CSPI) these are used.  Otherwise, the upper octet is written to
 * \e addr + 1 and then the lower octet is written to \e addr.
 *
 * @param fdev SDIO function to write to.
 * @param addr register address.
 * @param val  value to write.
 *
 * @return 0 on success.
 * @return -EIO if a low-level transport error occurred (e.g., CRC error),
 * @return -ETIMEDOUT if no response was received.
 *
 * @ingroup fdriver
 */
int sdioemb_write16(struct sdioemb_dev *fdev, uint32_t addr, uint16_t val)
{
	struct sdioemb_slot_priv *slotp = fdev->priv->slot->priv;

	return slotp->io_ops.write16(fdev, fdev->function, addr, val);
}

/**
 * Read an 8 bit wide function 0 register.
 *
 * @param fdev an SDIO function of the card.
 * @param addr register address.
 * @param val  returns the value read.
 *
 * @return 0 on success.
 * @return -EIO if a low-level transport error occurred (e.g., CRC error),
 * @return -ETIMEDOUT if no response was received.
 *
 * @ingroup fdriver
 */
int sdioemb_f0_read8(struct sdioemb_dev *fdev, uint32_t addr, uint8_t *val)
{
	struct sdioemb_slot_priv *slotp = fdev->priv->slot->priv;

	return slotp->io_ops.read8(fdev, 0, addr, val);
}

/**
 * Write an 8 bit wide function 0 register.
 *
 * @param fdev an SDIO function of the card.
 * @param addr register address.
 * @param val  value to write.
 *
 * @return 0 on success.
 * @return -EIO if a low-level transport error occurred (e.g., CRC error),
 * @return -ETIMEDOUT if no response was received.
 *
 * @ingroup fdriver
 */
int sdioemb_f0_write8(struct sdioemb_dev *fdev, uint32_t addr, uint8_t val)
{
	struct sdioemb_slot_priv *slotp = fdev->priv->slot->priv;

	return slotp->io_ops.write8(fdev, 0, addr, val);
}

/**
 * Read a buffer from an 8 bit wide card register/FIFO.
 *
 * @param fdev SDIO function to read from.
 * @param addr register/FIFO address.
 * @param data buffer to store the data read.
 * @param len  length of the buffer.
 *
 * @return 0 on success.
 * @return -EIO if a low-level transport error occurred (e.g., CRC error).
 * @return -ETIMEDOUT if no response or data was received.
 *
 * @ingroup fdriver
 */
int sdioemb_read(struct sdioemb_dev *fdev, uint32_t addr, void *data, size_t len)
{
	struct sdioemb_slot_priv *slotp = fdev->priv->slot->priv;

	return slotp->io_ops.read(fdev, fdev->function, addr, data, len);
}

/**
 * Writes a buffer to an 8 bit wide card register/FIFO.
 *
 * @param fdev SDIO function to write to.
 * @param addr register/FIFO address.
 * @param data buffer of data to write.
 * @param len  length of the buffer.
 *
 * @return 0 on success.
 * @return -EIO if a low-level transport error occurred (e.g., CRC error).
 * @return -ETIMEDOUT if no response was received.
 *
 * @ingroup fdriver
 */
int sdioemb_write(struct sdioemb_dev *fdev, uint32_t addr, const void *data, size_t len)
{
	struct sdioemb_slot_priv *slotp = fdev->priv->slot->priv;

	return slotp->io_ops.write(fdev, fdev->function, addr, data, len);
}

void sdioemb_read8_prepare(struct sdioemb_dev *fdev, uint32_t addr, struct sdioemb_cmd *cmd)
{
	struct sdioemb_slot_priv *slotp = fdev->priv->slot->priv;

	if (slotp->io_ops.read8 == sdio_io_read8) {
		cmd->sdio.cmd = 52;
		cmd->sdio.arg = SDIO_CMD52_ARG_FUNC(fdev->function) | SDIO_CMD52_ARG_ADDR(addr);
		cmd->data  = NULL;
		cmd->flags = SDIOEMB_CMD_FLAG_RESP_R5;
	} else {
		cmd->cspi.cmd  = CSPI_READ | CSPI_FUNC(fdev->function);
		cmd->cspi.addr = addr;
		cmd->cspi.val  = 0;
		cmd->data  = NULL;
		cmd->flags = SDIOEMB_CMD_FLAG_CSPI;
	}
}

int sdioemb_read8_result(struct sdioemb_cmd *cmd, uint8_t *data)
{
	int ret;

	ret = cmd_status_to_errno(cmd);
	if (ret < 0)
		return ret;

	if (cmd->flags & SDIOEMB_CMD_FLAG_CSPI)
		*data = cmd->cspi.val & 0xff;
	else
		*data = SDIO_R5_DATA(cmd->sdio.response.r5);
	return 0;
}
