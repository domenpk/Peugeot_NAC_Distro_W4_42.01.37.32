/*
 *  mod.c
 *
 *  latency tester
 *
 *  Author: Bernhard Kuhn (at freescale dot net)
 *  Copyright (C) 2015 Freescale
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
 */


#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/interrupt.h>
#include <linux/clk.h>
#include <asm/io.h>
#include <asm/irq_regs.h>


static int threshold = 2000;
module_param(threshold, int, 0);
MODULE_PARM_DESC(threshold, "reporting threshold");

static int period = 10000;
module_param(period, int, 0);
MODULE_PARM_DESC(period, "interrupt period");

static int stackdump = 0;
module_param(stackdump, int, 0);
MODULE_PARM_DESC(stackdump, "generate stackdump");

static int margin = 5;
module_param(margin, int, 0);
MODULE_PARM_DESC(margin, "period margin");


#define EPIT_BASE 0x020d4000
#define EPIT_SIZE 0x4000
#define EPIT_NAME "epit2"
#define EPIT_IRQ 89

#define EPIT_CR_CLKSRC_OFF             (0<<24)
#define EPIT_CR_CLKSRC_IPG_CLK         (1<<24)
#define EPIT_CR_CLKSRC_IPG_CLK_HIGHFRQ (2<<24)
#define EPIT_CR_CLKSRC_IPG_CLK_32K     (3<<24)
#define EPIT_CR_OM_DISCONNECTED        (0<<22)
#define EPIT_CR_OM_TOGGLE              (1<<22)
#define EPIT_CR_OM_CLEAR               (2<<22)
#define EPIT_CR_OM_SET                 (3<<22)
#define EPIT_CR_STOPEN                 (1<<21)
#define EPIT_CR_DOZEN                  (1<<20)
#define EPIT_CR_DBGEN                  (1<<19)
#define EPIT_CR_IOVW                   (1<<17)
#define EPIT_CR_SWR                    (1<<16)
#define EPIT_CR_PRESCALAR(x)           (((x-1)&0xfff)<<4)
#define EPIT_CR_RLD                    (1<<3)
#define EPIT_CR_OCIEN                  (1<<2)
#define EPIT_CR_ENMOD                  (1<<1)
#define EPIT_CR_EN                     (1<<0)
#define EPIT_SR_OCIF                   (1<<0)

typedef volatile struct {
	unsigned int cr;
	unsigned int sr;
	unsigned int lr;
	unsigned int cmpr;
	unsigned int cnr;  
} epit_t;


static epit_t *epit; 
static struct clk* clk;
static int cr;
static int period;          /* period duration in microseconds */
static int max = 0;         /* maximum latency detected */
static int ignore = 0;      /* ignore next latency measurement */
static unsigned int next;   /* compare value causing the next timer interrupt */


static irqreturn_t epit_irq_handler(int irq, void *dev_id) {
	int now, latency;
	int remaining;

	/* capture current counter value and acknowladge the interrupt */
	now = epit->cnr;
	epit->sr = EPIT_SR_OCIF;

	/* calculate the latency */
	latency = next - now;

	/* calculate the next regular interrupt time */
	next -= period;

	/* if we missed any periods or if we are too close to the next interrupt,
	   then restart at a later point from now */
	remaining = now - next;
	if(remaining<margin)
		next = now - margin;

	/* program the compare register for the next timer interrupt */
	epit->cmpr = next;

	/* ignore the current latency measurement in case the previous measurement caused
	   a reporting: the reporting itself may cause a high latency, especially when the
	   stack dump is enabled - we are not interessted in latencies caused by the reporting */
	if(ignore) {
		ignore = 0;
	}
	else {
		/* note the worst case latency */
		if(latency>max) max = latency;

		/* report the latency when it is bigger than the user supplied threshold */
		if (latency>threshold) {
			struct pt_regs *regs = get_irq_regs();
			printk("EPIT: latency = %i us (%pF)\n", latency, (void*)regs->ARM_pc);

			/* optionally dump the stack for further analysis */
			if(stackdump)
				dump_stack();

			/* ignore the results from the next latency measurement */
			ignore = 1;
		}
	}

	return IRQ_HANDLED;
}

static void epit_init(void) {
	unsigned long rate;
	int ticks_per_us;
	int retval;

	printk("EPIT: starting latency tester with threshold = %i us, period = %i us\n",threshold,period);

	/* map the timer register to virtual memory */
	epit = ioremap(EPIT_BASE, EPIT_SIZE);
	if (epit==NULL) goto err_epit;

	/* grab the time clock and enable it */
	clk = clk_get(NULL, EPIT_NAME);
	if (IS_ERR(clk)) goto err_clk;
	clk_prepare_enable(clk);

	/* setup the timer interrupt */
	retval = request_irq(EPIT_IRQ, epit_irq_handler, 0, "epit", NULL);
	if(retval) goto err_irq;

	/* setup the run-time parameters */
	rate = clk_get_rate(clk);
	ticks_per_us = rate/1000000;
	next = 0xffffffff - period;
	cr = EPIT_CR_PRESCALAR(ticks_per_us) | EPIT_CR_CLKSRC_IPG_CLK | EPIT_CR_OCIEN | EPIT_CR_ENMOD;

	/* setup the timer */
	epit->cr = cr;
	epit->lr = 0xffffffff;
	epit->cmpr = next;
	epit->sr = EPIT_SR_OCIF;
	epit->cr = cr | EPIT_CR_EN;

	return;

err_irq:
	clk_put(clk);
err_clk:
	iounmap(epit);
err_epit:
	return;
}

static void epit_exit(void) {
	epit->cr = cr;
	free_irq(EPIT_IRQ, NULL);
	clk_disable_unprepare(clk);
	clk_put(clk);
	iounmap(epit);

	printk("EPIT: worst case latency = %i us\n",max);
}

static int epit_mod_init(void) {
	epit_init();
	return 0;
}

static void epit_mod_exit(void) {
	epit_exit();
}

module_init(epit_mod_init);
module_exit(epit_mod_exit);

MODULE_LICENSE("GPL");
