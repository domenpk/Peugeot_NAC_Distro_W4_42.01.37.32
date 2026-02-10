/*
 *       Copyright (c) Continental AG and subsidiaries 2014.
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

/**
 *  History:
 *  Date            Author                  Reason
 *  06.06.2018      Sergiu Leu              (WaveXRbt#2742)  1.1.16: Fix synchronization problem
 *  24.11.2016      Sergiu Leu              (MRNEVSgp#32955) 1.1.15: /dev/vuc_can encrease rx fifo
 *  18.08.2016      Sergiu Leu              (MRNEVSgp#25855) commtest: vuc_test receiving correction
 *  11.08.2016      Sergiu Leu              (MRNEVSgp#27649) change device creation order to: cdev_add, create_device
 *  22.06.2016      Sergiu Leu              Add vuc_key3 (MRNEVSgp#24792)
 *  09.07.2015      Vishal Dhotre           Fix compiler warning(MRNEVSgp#3533). Corrected the drivers' de-init sequence.
 *  23.06.2015      Eugene Ceballo          Added engine sound driver(MRNEVSgp#4539)
 *  13.11.2014      Dan Dulman              Merged parallel versions. Increased version string to 1.0.9
 *  07.08.2014      George Nechifor         Call rtp sync immediately after initialization
 *  06.08.2014      Dan Dulman              Added /dev/vuc_test device for testing the communication over RTP and STL (OvipRbt#15028, OvipRbt#18729)
 *  26.06.2014      Cosmin Vrinceanu        Increased version string to 1.0.2(OvipRbt#15986)
 *  29.05.2014      Marian Postevca         Added a version print
 */
 
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/kthread.h>
#include <linux/device.h>
#include <linux/delay.h>
#include <linux/random.h>
#include <inc/acm.h>
#include <inc/vuc.h>
#include <inc/spi.h>
#include <inc/perf_rb.h>
#include <inc/latency_rb.h>
#include <linux/kmod_tracing.h>
#include <inc/vuc_sim.h>

#define NTW_VERSION	(KERN_INFO"ntw: rtp version: 1.1.16")

static int __init ntw_init(void)
{
	int ret = 0;
    kmod_trace(NTW_VERSION);
	printk(NTW_VERSION);
	timestamp_rb_init();
#ifdef LATENCY_RB
	kmod_trace(KERN_INFO"Latency ringbuffer activated\n");
	printk(KERN_INFO"Latency ringbuffer activated\n");
	latency_rb_init();
#endif
#if 0
	ret = acm_init();
	if( ret < 0 )
	{
		goto fail_acm;
	}
#endif
	ret = vuc_init();
	if( ret < 0 )
	{
		goto fail_vuc;
	}

	ret = aud_vuc_init();
	if( ret < 0 )
	{
		goto fail_aud;
	}

	ret = blu_vuc_init();
	if( ret < 0 )
	{
		goto fail_blu;
	}

	ret = can_vuc_init();
	if( ret < 0 )
	{
		goto fail_can;
	}

	ret = canspy_vuc_init();
	if( ret < 0 )
	{
		goto fail_canspy;
	}

	ret = dab_vuc_init();
	if( ret < 0 )
	{
		goto fail_dab;
	}

	ret = dabserv_vuc_init();
	if( ret < 0 )
	{
		goto fail_dabserv;
	}

	ret = dia_vuc_init();
	if( ret < 0 )
	{
		goto fail_dia;
	}

	ret = ecnr_vuc_init();
	if( ret < 0 )
	{
		goto fail_ecnr;
	}

	ret = err_vuc_init();
	if( ret < 0 )
	{
		goto fail_err;
	}

	ret = key_vuc_init();
	if( ret < 0 )
	{
		goto fail_key;
	}

	ret = key2_vuc_init();
	if( ret < 0 )
	{
		goto fail_key2;
	}

	ret = key3_vuc_init();
	if( ret < 0 )
	{
		goto fail_key3;
	}

	ret = lvds_vuc_init();
	if( ret < 0 )
	{
		goto fail_lvds;
	}

	ret = pro_vuc_init();
	if( ret < 0 )
	{
		goto fail_pro;
	}

	ret = rad_vuc_init();
	if( ret < 0 )
	{
		goto fail_rad;
	}

	ret = sel_vuc_init();
	if( ret < 0 )
	{
		goto fail_sel;
	}

	ret = spy_vuc_init();
	if( ret < 0 )
	{
		goto fail_spy;
	}

	ret = swl_vuc_init();
	if( ret < 0 )
	{
		goto fail_swl;
	}

	ret = sys_vuc_init();
	if( ret < 0 )
	{
		goto fail_sys;
	}

	ret = test_vuc_init();
	if( ret < 0 )
	{
		goto fail_test;
	}

	printk("ntw: pers_vuc_init\n");
	ret = pers_vuc_init();
	if( ret < 0 )
	{
		printk("ntw: err pers_vuc_init\n");
		goto fail_pers;
	}

	ret = tra_vuc_init();
	if( ret < 0 )
	{
		goto fail_tra;
	}
	ret = mx6Q_spi_init();
	if( ret < 0 )
	{
		goto fail_spi_driver;
	}

	ret = sim_vuc_init();
	if( ret < 0 )
	{
		goto fail_sim;
	}

	ret = usbvbus_vuc_init();
	if( ret < 0 )
	{
		goto fail_usbvbus;
	}
	printk("ntw: amp_vuc_init\n");
	ret = amp_vuc_init();
	if( ret < 0 )
	{
		printk("ntw: err amp_vuc_init\n");
		goto fail_amp;
	}

	ret = lcev_vuc_init();
	if( ret < 0 )
	{
		printk("ntw: err lcev_vuc_init\n");
		goto fail_lcevent;
	}

	ret = engsnd_vuc_init();
	if( ret < 0 )
	{
		printk("ntw: err engsnd_vuc_init\n");
		goto fail_engsnd;
	}

    /* must be after all initialiation functions 
       to avoid using uninitialized data */
	if (!rtp_admin_get_sync_state()) {
        rtp_admin_process_sync();	
	}
	kmod_trace(KERN_DEBUG"ntw: done init\n");
    printk("ntw: done init\n");

	return ret;

fail_engsnd:
	lcev_vuc_exit();
fail_lcevent:
	amp_vuc_exit();
fail_amp:
fail_usbvbus:
	usbvbus_vuc_exit();
fail_sim:
	sim_vuc_exit();
fail_spi_driver:
	tra_vuc_exit();
fail_pers:
	pers_vuc_exit();
fail_tra:
	test_vuc_exit();
fail_test:
	sys_vuc_exit();
fail_sys:
	swl_vuc_exit();
fail_swl:
	spy_vuc_exit();
fail_spy:
	sel_vuc_exit();
fail_sel:
	rad_vuc_exit();
fail_rad:
	pro_vuc_exit();
fail_pro:
	lvds_vuc_exit();
fail_lvds:
    key3_vuc_exit();
fail_key3:
	key2_vuc_exit();
fail_key2:
	key_vuc_exit();
fail_key:
	err_vuc_exit();
fail_err:
	ecnr_vuc_exit();
fail_ecnr:
	dia_vuc_exit();
fail_dia:
	dabserv_vuc_exit();
fail_dabserv:
	dab_vuc_exit();
fail_dab:
	canspy_vuc_exit();
fail_canspy:
	can_vuc_exit();
fail_can:
	blu_vuc_exit();
fail_blu:
	aud_vuc_exit();
fail_aud:
	vuc_exit();
fail_vuc:
#if 0
	acm_exit();
fail_acm:
#endif
	return ret;
}

static void __exit ntw_exit(void)
{
	usbvbus_vuc_exit();
	sim_vuc_exit();
	pers_vuc_exit();
	tra_vuc_exit();
	test_vuc_exit();
	sys_vuc_exit();
	swl_vuc_exit();
	spy_vuc_exit();
	sel_vuc_exit();
	rad_vuc_exit();
	pro_vuc_exit();
	lvds_vuc_exit();
	key3_vuc_exit();
	key2_vuc_exit();
	key_vuc_exit();
	err_vuc_exit();
	ecnr_vuc_exit();
	dia_vuc_exit();
	dabserv_vuc_exit();
	dab_vuc_exit();
	canspy_vuc_exit();
	can_vuc_exit();
	blu_vuc_exit();
	amp_vuc_exit();
	lcev_vuc_exit();
	engsnd_vuc_exit();
	aud_vuc_exit();
	vuc_exit();
	#if 0
	acm_exit();
	#endif
}

module_init(ntw_init);
module_exit(ntw_exit);

MODULE_DESCRIPTION("NTW");
MODULE_AUTHOR("Continental Automotive Romania(Iasi)");
MODULE_LICENSE("GPL");
