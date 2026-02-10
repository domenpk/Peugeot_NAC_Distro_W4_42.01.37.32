# Copyright (c) Continental AG and subsidiaries 2013
#
# This program is free software; you can redistribute it and/or
# modify it under the terms of the GNU General Public License
# as published by the Free Software Foundation; version 2 of the License.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program; if not, write to the Free Software
# Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.

# Makefile for USB monitor
#
# Author : Marian Postevca
# Date :   05-March-2014

ccflags-y := -Idrivers/usb/misc/usbdiag/inc
ccflags-y += -Idrivers/usb/misc/usbdiag/pub
obj-$(CONFIG_USB_CONTIDIAG) += usbdiag.o

usbdiag-y := src/usbdiag_devnode.o src/usbdiag_main.o src/usbdiag_trace.o src/usbdiag_mon.o src/usbdiag_device.o
