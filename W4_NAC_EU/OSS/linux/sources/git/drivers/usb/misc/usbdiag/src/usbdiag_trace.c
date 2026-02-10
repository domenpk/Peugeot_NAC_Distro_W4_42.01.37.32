/*
 *       Copyright (c) Continental AG and subsidiaries 2013
 *
 *       This program is free software; you can redistribute it and/or
 *       modify it under the terms of the GNU General Public License
 *       as published by the Free Software Foundation; version 2 of the License.
 *
 *       This program is distributed in the hope that it will be useful,
 *       but WITHOUT ANY WARRANTY; without even the implied warranty of
 *       MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *       GNU General Public License for more details.
 *
 *       You should have received a copy of the GNU General Public License
 *       along with this program; if not, write to the Free Software
 *       Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

#define KMOD_TRACING_ON

#include <linux/kmod_tracing.h>
#include <linux/kernel.h>
#include "usbdiag_trace.h"
#include "usbdiag.h"
#include <asm/atomic.h>

static atomic_t g_traceDestination = ATOMIC_INIT(USB_DIAG_DEFAULT_TRACE_DESTINATION);

/*! \fn void usbdiag_trace_internal(const char *fmt, char *file, int line, ... )
    \brief Called by the usbdiag_trace macro for printing a trace
    \param[in] fmt - The format string of the data to print
    \param[in] file - File name of the .c file in which the trace is called
    \param[in] line - The line number of the trace
    \param[in] ... - Parameters to print
    \retval None
*/
void usbdiag_trace_internal(const char *fmt, const char *file, int line, ... )
{
	va_list args;
    E_USBDIAG_TRACE_DESTINATION currentDestination;

    currentDestination = (E_USBDIAG_TRACE_DESTINATION)atomic_read(&g_traceDestination);
    switch(currentDestination) {
        case USB_DIAG_TRACE_PRINTK:
            printk(USBDIAG_TAG"%s: %i: ", file, line);
            va_start( args, line );
            vprintk( fmt, args );
            va_end( args );
            break;
        case USB_DIAG_TRACE_KMOD:
            va_start( args, line );
            kmod_vtraceL(fmt, file, line, args);
            va_end( args );
            break;
        case USB_DIAG_TRACE_OFF:
            /* break; */
        case USB_DIAG_TRACE_MAX:
            /* break; */
        default:
            /* do nothing */
            break;
    }
}

/*! \fn void usbdiag_set_trace_direction(bool defaultDirection)
    \brief Switch the printing between printk and printing in /sys/kernel/debug/usb/conti_usbdiag
    \param[in] defaultDirection - if true printing will be done by printk, if false printing will be done in /sys/...
    \retval None
*/
void usbdiag_set_trace_destination(E_USBDIAG_TRACE_DESTINATION destination)
{
    if ((destination < USB_DIAG_TRACE_OFF) || (destination >= USB_DIAG_TRACE_MAX)) {
        usbdiag_trace(USBDIAG_W"invalid trace destination %d", destination);
    }
    if (USB_DIAG_TRACE_OFF == destination) {
        usbdiag_trace(USBDIAG_I"Turning tracing off");
    }
    atomic_set(&g_traceDestination, (int)destination);
    usbdiag_trace(USBDIAG_I"Tracing destination set to %d", destination);
}
