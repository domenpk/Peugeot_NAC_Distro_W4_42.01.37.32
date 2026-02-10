/*
 *  LVDS Driver Wave1_5: Custom UART device for Freescale IMX6Q LVDS display driver
 *
 *
 *  Copyright (c) Continental AG and subsidiaries 2013,2014
 *
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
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
 * History of changes:
 *  Date                Author                  Reason
 *  04.11.2014       	Aboobacker Siddiq       Adapted for NAC RCC CN Board 
 *  12.10.2014          Andrei Zanoaga          patched for kernel 3.10 (no device tree)
 *  23.10.2014          Mihaela Carp            OvipRbt#23596: SOP2:LVDS: dump register content of UART driver & serializer at startup
 *  14.06.2013          Andrei Zanoaga          Add new function
 *  25.03.2013          Ionut Frunza            Small bug fixes
 *  13.03.2013          Ionut Frunza            First version
 */

#ifndef MX6_LVDS_UART_H
#define MX6_LVDS_UART_H

#define RX_FLAG_RING_OVERRUN                 (1 << 1)
#define RX_FLAG_PRERR                        (1 << 2)
#define RX_FLAG_FRMERR                       (1 << 4)
#define RX_FLAG_FIFO_OVERRUN                 (1 << 5)

#define LVDS_UART_ERR_IRQ                    0x00000001
/* base value used for LVDS UART driver errors */
#define LVDS_UART_ERR                        0x70100000
/* UART controller cannot be configured */
#define LVDS_ERR_UART_CONFIG                 (LVDS_UART_ERR + 1)



#define UART3_SOP1                         0
#define UART3_SOP2                         1
#define UART3_MODE                         UART3_SOP1

#include <linux/of_address.h>
#define IO_ADDRESS(x)   (void*)ioremap_nocache(x,sizeof(void*))



/**
 * @par Function Description:
 * read data from UART driver internal buffer in blocking or none blocking mode
 *
 * @param  read_buf      inout : pointer to read buffer
 * @param  len              in : the length to be read
 * @param  read_timeout_us  in : the timeout for read opperation in microseconds
 *         or 0 in case of noneblocking read
 * @param  error_flags     out : accumulated RX error flags with possible values:
 *         RX_FLAG_RING_OVERRUN, RX_FLAG_PRERR, RX_FLAG_FRMERR, RX_FLAG_FIFO_OVVERUN
 *         or a combination of these flags.
 *         for example if RX_FLAG_PRERR is set, at least one byte in read buffer
 *         had parity error
 * @return the number of actual read bytes or negative value in case of error
 *  -EINVAL: parameters are invalid
 * @note:
 *
 */
int mx6_uart4_receive(char *read_buf, int len, unsigned long read_timeout_us, unsigned int *error_flags);



/**
 * @par Function Description:
 * send data to UART device in blocking or none blocking mode
 *
 * @param  buf                 in : pointer to data to be written
 * @param  len                 in : the length to be written
 * @param  sending_timeout_us  in : the timeout for write opperation in microseconds
 *         or 0 in case of none blocking write. If blocking write is requested,
 *         the call will exit when the TX finishes or when the requested timer expires.
 *
 * @return: number of bytes actually transmitted. A timeout event occured if the
 *          return value is smaller than len
 *
 *
 * @note: the function is optimized for the number of task-interrupt switches,
 * for big data chunks and small timeouts, it is possible that the function
 * will exit after the timeout and report all data has been sent, but in fact some data
 * might be still in the TX ring buffer and might wait to be sent from interrupt.
 * if timeout precision is preffered, the size of the tx ring buffer must be decreased
 * Nevertheless the data taht is reported as sent, will be eventually sent
 *
 */
int mx6_uart4_send(const char *buf, int len, unsigned long sending_timeout_us);



/**
 * @par Function Description:
 * initialize and configure UART4 port for LVDS display driver
 *
 * @param none
 * @return 0 on success, different than 0 otherwise (erro code)
 *            LVDS_ERR_UART_CONFIG
 * @note:
 *
 */
int lvds_mx6_uart4_init(void);



/**
 * @par Function Description:
 * deinitialize the UART4 port driver
 *
 * @param none
 * @return none
 *
 * @note:
 *
 */
void lvds_mx6_uart4_deinit(void);



/**
 * @par Function Description:
 * returns the number or received bytes from the driver start
 *
 * @param  none
 * @return number of received bytes
 *
 * @note:
 *
 */
int mx6_uart_get_rx_count(void);



/**
 * @par Function Description:
 * fills the output parameters with the current number of parity errors,
 * frame errors and the number of RX FIFO overruns
 *
 * @param  parity_err_count  out   pointer the number of parity errors
 * @param  frame_err_count   out   pointer the number of frame errors
 * @param  overrun_count     out   pointer the number of RX FIFO overruns
 * @return 0 in case of success, -1 otherwise
 *
 * @note:
 *
 */
int mx6_uart_get_rx_errors(int * parity_err_count, int * frame_err_count, int *overrun_count);

/**  @fn void CleanGarbageInUartBuffer()
 *
 *   @brief Reads all bytes from the wart buffer.
 *
 *   @return
 */
void CleanGarbageInUartBuffer(void);


/**
 * @brief   Print uart registers.
 * @param   none
 * @return  none
 */
void uart_printregisters(void);


#endif
