/*
 * Freescale GPMI NAND Flash Driver
 *
 * Copyright (C) 2008-2014 Freescale Semiconductor, Inc.
 * Copyright (C) 2008 Embedded Alley Solutions, Inc.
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
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */
#include <linux/delay.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/slab.h>

#include <uapi/mtd/vlow_handler.h>
#include <uapi/mtd/gpmi-nand.h>

#include "gpmi-regs.h"
#include "bch-regs.h"

#define ERASETHRESHOLD_DEFAULT 25
#define SCRUBTHRESHOLD_DEFAULT 25

// Ksc 2015
extern unsigned char *PtrDmaDescrMemArray;

extern int gpmipolling;
extern int gpmikeepclocked;
extern int gpmicachedread;
extern int gpmierasethreshold;
extern int gpmiscrubthreshold;
extern int gpmifrequency;
extern int gpmidatasetup;
extern int gpmidatahold;
extern int gpmiaddresssetup;
extern int gpmilifecyclemarkers;
extern int gpminumplanes;
extern int gpmiforceaddress;
extern int gpmiignorelegacybbt;
extern int gpmiignorelegacybbtassumegood;
extern int gpmiassumelegacybbt;

static int bch_mode_preset;
static int gpmi_ctrl1_preset;
static int gpmi_timing0_preset;
static int manualtiming;

struct rw_cmd_s {
	unsigned char cycle1[6];
	unsigned char cycle2[1];
	unsigned char res0;
};

struct onebyte_cmd_s {
	unsigned char cycle[1];
	unsigned char res0[3];  
};

struct changereadcolumn_cmd_s {
	unsigned char cycle1[3];
	unsigned char cycle2[1];
	unsigned char res0[4];
};

static inline void gpmi_nand_onebyte_cmd_prepare(struct onebyte_cmd_s *onebyte_cmd, unsigned char byte) {
	onebyte_cmd->cycle[0] = byte;
}

static inline void gpmi_nand_rw_cmd_prepare(struct rw_cmd_s* rw_cmd, unsigned char cmd_cycle1, unsigned int offset, unsigned int page, unsigned int cmd_cycle2) {
	/* setup read command cycle 1 and 2 buffers */
	rw_cmd->cycle1[0] = cmd_cycle1; /* read/program page 1st cycle */
	rw_cmd->cycle1[1] = (offset >> 0) & 0xff; /* column address 1 */
	rw_cmd->cycle1[2] = (offset >> 8) & 0xff; /* column address 2 */
	rw_cmd->cycle1[3] = (page >>  0) & 0xff;  /* row address 1 */
	rw_cmd->cycle1[4] = (page >>  8) & 0xff;  /* row address 2 */
	rw_cmd->cycle1[5] = (page >> 16) & 0xff;  /* row address 3 */
	rw_cmd->cycle2[0] = cmd_cycle2; /* read/program page 2nd cycle */
}

static inline void gpmi_nand_changereadcolumn_cmd_prepare(struct changereadcolumn_cmd_s *changereadcolumn_cmd, unsigned int offset) {
	/* setup erase command cycle 1 and 2 buffers */
	changereadcolumn_cmd->cycle1[0] = NAND_CMD_RNDOUT0;      /* random data out 1st cycle */
	changereadcolumn_cmd->cycle1[1] = (offset >> 0) & 0xff;  /* column address 1 */
	changereadcolumn_cmd->cycle1[2] = (offset >> 8) & 0xff; /* column address 2 */
	changereadcolumn_cmd->cycle2[0] = NAND_CMD_RNDOUTSTART;  /* random data out 2nd cycle */
}

#if IS_ENABLED(CONFIG_MTD_NAND_VLOW_HANDLER)
extern volatile unsigned int vlow_condition;
#endif

static struct timing_threshod timing_default_threshold = {
	.max_data_setup_cycles       = (BM_GPMI_TIMING0_DATA_SETUP >>
						BP_GPMI_TIMING0_DATA_SETUP),
	.internal_data_setup_in_ns   = 0,
	.max_sample_delay_factor     = (BM_GPMI_CTRL1_RDN_DELAY >>
						BP_GPMI_CTRL1_RDN_DELAY),
	.max_dll_clock_period_in_ns  = 32,
	.max_dll_delay_in_ns         = 16,
};

#define MXS_SET_ADDR		0x4
#define MXS_CLR_ADDR		0x8
/*
 * Clear the bit and poll it cleared.  This is usually called with
 * a reset address and mask being either SFTRST(bit 31) or CLKGATE
 * (bit 30).
 */
static int clear_poll_bit(void __iomem *addr, u32 mask)
{
	int timeout = 0x400;

	/* clear the bit */
	writel(mask, addr + MXS_CLR_ADDR);

	/*
	 * SFTRST needs 3 GPMI clocks to settle, the reference manual
	 * recommends to wait 1us.
	 */
	udelay(1);

	/* poll the bit becoming clear */
	while ((readl(addr) & mask) && --timeout)
		/* nothing */;

	return !timeout;
}

#define MODULE_CLKGATE		(1 << 30)
#define MODULE_SFTRST		(1 << 31)
/*
 * The current mxs_reset_block() will do two things:
 *  [1] enable the module.
 *  [2] reset the module.
 *
 * In most of the cases, it's ok.
 * But in MX23, there is a hardware bug in the BCH block (see erratum #2847).
 * If you try to soft reset the BCH block, it becomes unusable until
 * the next hard reset. This case occurs in the NAND boot mode. When the board
 * boots by NAND, the ROM of the chip will initialize the BCH blocks itself.
 * So If the driver tries to reset the BCH again, the BCH will not work anymore.
 * You will see a DMA timeout in this case. The bug has been fixed
 * in the following chips, such as MX28.
 *
 * To avoid this bug, just add a new parameter `just_enable` for
 * the mxs_reset_block(), and rewrite it here.
 */
static int gpmi_reset_block(void __iomem *reset_addr, bool just_enable)
{
	int ret;
	int timeout = 0x400;

	/* clear and poll SFTRST */
	ret = clear_poll_bit(reset_addr, MODULE_SFTRST);
	if (unlikely(ret))
		goto error;

	/* clear CLKGATE */
	writel(MODULE_CLKGATE, reset_addr + MXS_CLR_ADDR);

	if (!just_enable) {
		/* set SFTRST to reset the block */
		writel(MODULE_SFTRST, reset_addr + MXS_SET_ADDR);
		udelay(1);

		/* poll CLKGATE becoming set */
		while ((!(readl(reset_addr) & MODULE_CLKGATE)) && --timeout)
			/* nothing */;
		if (unlikely(!timeout))
			goto error;
	}

	/* clear and poll SFTRST */
	ret = clear_poll_bit(reset_addr, MODULE_SFTRST);
	if (unlikely(ret))
		goto error;

	/* clear and poll CLKGATE */
	ret = clear_poll_bit(reset_addr, MODULE_CLKGATE);
	if (unlikely(ret))
		goto error;

	return 0;

error:
	pr_err("%s(%p): module reset timeout\n", __func__, reset_addr);
	return -ETIMEDOUT;
}

static int __gpmi_enable_clk(struct gpmi_nand_data *this, bool v)
{
	struct clk *clk;
	int ret;
	int i;

	for (i = 0; i < GPMI_CLK_MAX; i++) {
		clk = this->resources.clock[i];
		if (!clk)
			break;

		if (v) {
			ret = clk_prepare_enable(clk);
			if (ret)
				goto err_clk;
		} else {
			clk_disable_unprepare(clk);
		}
	}
	return 0;

err_clk:
	for (; i > 0; i--)
		clk_disable_unprepare(this->resources.clock[i - 1]);
	return ret;
}

int gpmi_clk_set_rate(struct gpmi_nand_data *this, int rate)
{
	struct clk *clk = this->resources.clock[0];
	bool enabled = __clk_is_enabled(clk);
	int ret = 0;

	if(enabled)
		clk_disable_unprepare(clk);

	clk_set_rate(clk, rate);

	if(enabled)
		ret = clk_prepare_enable(clk);

	return ret;
}

#define gpmi_enable_clk(x) __gpmi_enable_clk(x, true)
#define gpmi_disable_clk(x) __gpmi_enable_clk(x, false)

int gpmi_init(struct gpmi_nand_data *this)
{
	struct resources *r = &this->resources;
	int ret;

	ret = gpmi_enable_clk(this);
	if (ret)
		goto err_out;

	/* check if the bootloader had a preference on certain settings */
	bch_mode_preset = readl(r->bch_regs + HW_BCH_MODE);
	gpmi_ctrl1_preset = readl(r->gpmi_regs + HW_GPMI_CTRL1);
	gpmi_timing0_preset = readl(r->gpmi_regs + HW_GPMI_TIMING0);

	ret = gpmi_reset_block(r->gpmi_regs, false);
	if (ret)
		goto err_out;

	/*
	 * Reset BCH here, too. We got failures otherwise :(
	 * See later BCH reset for explanation of MX23 handling
	 */
	ret = gpmi_reset_block(r->bch_regs, GPMI_IS_MX23(this));
	if (ret)
		goto err_out;


	/* Choose NAND mode. */
	writel(BM_GPMI_CTRL1_GPMI_MODE, r->gpmi_regs + HW_GPMI_CTRL1_CLR);

	/* Set the IRQ polarity. */
	writel(BM_GPMI_CTRL1_ATA_IRQRDY_POLARITY,
				r->gpmi_regs + HW_GPMI_CTRL1_SET);

	/* Disable Write-Protection. */
	writel(BM_GPMI_CTRL1_DEV_RESET, r->gpmi_regs + HW_GPMI_CTRL1_SET);

	/* Select BCH ECC. */
	writel(BM_GPMI_CTRL1_BCH_MODE, r->gpmi_regs + HW_GPMI_CTRL1_SET);

	/*
	 * Decouple the chip select from dma channel. We use dma0 for all
	 * the chips.
	 */
	writel(BM_GPMI_CTRL1_DECOUPLE_CS, r->gpmi_regs + HW_GPMI_CTRL1_SET);

	if(!gpmikeepclocked)
		gpmi_disable_clk(this);
	return 0;
err_out:
	return ret;
}

/* This function is very useful. It is called only when the bug occur. */
void gpmi_dump_info(struct gpmi_nand_data *this)
{
	struct resources *r = &this->resources;
	struct bch_geometry *geo = &this->bch_geometry;
	u32 reg;
	int i;
	// KSc 2015	
	unsigned char	*ptr;
	unsigned int	reg_value;
	void		*reg_ptr;

	dev_err(this->dev, "Show GPMI registers :\n");
	for (i = 0; i <= HW_GPMI_DEBUG / 0x10 + 1; i++) {
		reg = readl(r->gpmi_regs + i * 0x10);
		dev_err(this->dev, "offset 0x%.3x : 0x%.8x\n", i * 0x10, reg);
	}

	/* start to print out the BCH info */
	dev_err(this->dev, "Show BCH registers :\n");
	for (i = 0; i <= HW_BCH_VERSION / 0x10 + 1; i++) {
		reg = readl(r->bch_regs + i * 0x10);
		dev_err(this->dev, "offset 0x%.3x : 0x%.8x\n", i * 0x10, reg);
	}
	dev_err(this->dev, "BCH Geometry :\n"
		"GF length              : %u\n"
		"ECC Strength           : %u\n"
		"Page Size in Bytes     : %u\n"
		"Metadata Size in Bytes : %u\n"
		"ECC Chunk Size in Bytes: %u\n"
		"ECC Chunk Count        : %u\n"
		"Payload Size in Bytes  : %u\n"
		"Auxiliary Size in Bytes: %u\n"
		"Auxiliary Status Offset: %u\n"
		"Block Mark Byte Offset : %u\n"
		"Block Mark Bit Offset  : %u\n",
		geo->gf_len,
		geo->ecc_strength,
		geo->page_size,
		geo->metadata_size,
		geo->ecc_chunk_size,
		geo->ecc_chunk_count,
		geo->payload_size,
		geo->auxiliary_size,
		geo->auxiliary_status_offset,
		geo->block_mark_byte_offset,
		geo->block_mark_bit_offset);

	// KSc 2015
	reg_ptr = ioremap (0x020E0000, 0x1000); /* IOMUXC */
	if (reg_ptr) {
		reg_value = readl (reg_ptr + 0x02d4);
		dev_err(this->dev, "read %08X from CLE register\n", reg_value);
		reg_value = readl (reg_ptr + 0x02d8);
		dev_err(this->dev, "read %08X from ALE register\n", reg_value);
		reg_value = readl (reg_ptr + 0x02e0);
		dev_err(this->dev, "read %08X from R/B register\n", reg_value);
		reg_value = readl (reg_ptr + 0x02e4);
		dev_err(this->dev, "read %08X from CS register\n", reg_value);
		iounmap (reg_ptr);
	}
	iounmap (reg_ptr);

	reg_ptr = ioremap (0x00110000, 0x1000); /* APBH DMA */
	if (reg_ptr) {
		reg_value = readl (reg_ptr);
		dev_err(this->dev, "read %08X from APBH_CTRL00 register\n", reg_value);
		reg_value = readl (reg_ptr + 0x10);
		dev_err(this->dev, "read %08X from APBH_CTRL10 register\n", reg_value);
		reg_value = readl (reg_ptr + 0x20);
		dev_err(this->dev, "read %08X from APBH_CTRL20 register\n", reg_value);
		reg_value = readl (reg_ptr + 0x120);
		dev_err(this->dev, "read %08X from APBH_CH0_CMD register\n", reg_value);
		reg_value = readl (reg_ptr + 0x130);
		dev_err(this->dev, "read %08X from APBH_CH0_BAR register\n", reg_value);
		reg_value = readl (reg_ptr + 0x140);
		dev_err(this->dev, "read %08X from APBH_CH0_SEMA register\n", reg_value);
		iounmap (reg_ptr);
	}
	iounmap (reg_ptr);

	// print out the first 32 DMA descriptors from the DMA descriptor buffer
	ptr = PtrDmaDescrMemArray;
	if(ptr) {
		dev_err(this->dev, "Descriptor Chain in RAM is: \n");
		reg_value = 0;
		for (i = 0; i < 32; i++) {
			dev_err(this->dev, "offset=0x%04x %02x %02x %02x %02x %02x %02x "
				"%02x %02x %02x %02x %02x %02x %02x %02x %02x %02x\n", 
				reg_value, ptr[0], ptr[1], ptr[2], ptr[3], ptr[4],
				ptr[5],	ptr[6], ptr[7], ptr[8], ptr[9], ptr[10],
				ptr[11], ptr[12], ptr[13], ptr[14], ptr[15]);
			ptr += 16;
			reg_value += 16;
			dev_err(this->dev, "offset=0x%04x %02x %02x %02x %02x %02x %02x "
				"%02x %02x %02x %02x %02x %02x %02x %02x %02x %02x\n",
				reg_value, ptr[0], ptr[1], ptr[2], ptr[3], ptr[4],
				ptr[5], ptr[6], ptr[7], ptr[8], ptr[9], ptr[10],
				ptr[11], ptr[12], ptr[13], ptr[14], ptr[15]);
			ptr += 16;
			reg_value += 16;
			dev_err(this->dev, "offset=0x%04x %02x %02x %02x %02x\n",
				reg_value, ptr[0], ptr[1], ptr[2], ptr[3]);
			ptr += 4;
			reg_value += 4;
		}
	}

}

static void bch_set_layout(struct gpmi_nand_data *this, int M, int N, int S)
{
	struct resources *r = &this->resources;
	struct bch_geometry *bch_geo = &this->bch_geometry;

	unsigned int new_bch_layout0;
	unsigned int new_bch_layout1;

	new_bch_layout0 = BF_BCH_FLASH0LAYOUT0_NBLOCKS(N)
		| BF_BCH_FLASH0LAYOUT0_META_SIZE(M)
		| BF_BCH_FLASH0LAYOUT0_ECC0(bch_geo->ecc_strength >> 1, this)
		| BF_BCH_FLASH0LAYOUT0_DATA0_SIZE(bch_geo->ecc_chunk_size, this);

	if(new_bch_layout0 != this->bch_layout0) {
		this->bch_layout0 = new_bch_layout0;
		writel(new_bch_layout0, r->bch_regs + HW_BCH_FLASH0LAYOUT0);
	}

	new_bch_layout1 = BF_BCH_FLASH0LAYOUT1_PAGE_SIZE(S)
		| BF_BCH_FLASH0LAYOUT1_ECCN(bch_geo->ecc_strength >> 1, this)
		| BF_BCH_FLASH0LAYOUT1_DATAN_SIZE(bch_geo->ecc_chunk_size, this);
	
	if(new_bch_layout1 != this->bch_layout1) {
		this->bch_layout1 = new_bch_layout1;
		writel(new_bch_layout1, r->bch_regs + HW_BCH_FLASH0LAYOUT1);
	}	
}

static void bch_set_fullpagelayout(struct gpmi_nand_data *this)
{
	struct bch_geometry *bch_geo = &this->bch_geometry;
	bch_set_layout(this, bch_geo->metadata_size, bch_geo->ecc_chunk_count - 1, bch_geo->page_size);
}

/* Configures the geometry for BCH.  */
int bch_set_geometry(struct gpmi_nand_data *this)
{
	struct resources *r = &this->resources;
	struct bch_geometry *bch_geo = &this->bch_geometry;
	unsigned int block_count;
	unsigned int block_size;
	unsigned int metadata_size;
	unsigned int ecc_strength;
	unsigned int page_size;
	unsigned int gf_len;
	int ret;

	if (common_nfc_set_geometry(this))
		return !0;

	block_count   = bch_geo->ecc_chunk_count - 1;
	block_size    = bch_geo->ecc_chunk_size;
	metadata_size = bch_geo->metadata_size;
	ecc_strength  = bch_geo->ecc_strength >> 1;
	page_size     = bch_geo->page_size;
	gf_len        = bch_geo->gf_len;

	if(!gpmikeepclocked) {
		ret = gpmi_enable_clk(this);
		if (ret)
			goto err_out;
	}

	/*
	* Due to erratum #2847 of the MX23, the BCH cannot be soft reset on this
	* chip, otherwise it will lock up. So we skip resetting BCH on the MX23.
	* On the other hand, the MX28 needs the reset, because one case has been
	* seen where the BCH produced ECC errors constantly after 10000
	* consecutive reboots. The latter case has not been seen on the MX23
	* yet, still we don't know if it could happen there as well.
	*/
	ret = gpmi_reset_block(r->bch_regs, GPMI_IS_MX23(this));
	if (ret)
		goto err_out;

	bch_set_fullpagelayout(this);

	/* Set *all* chip selects to use layout 0. */
	writel(0, r->bch_regs + HW_BCH_LAYOUTSELECT);

	if(gpmipolling) {
		/* Disable interrupts. (we are running in polling mode) */
		writel(BM_BCH_CTRL_COMPLETE_IRQ_EN,
		       r->bch_regs + HW_BCH_CTRL_CLR);
	}
	else {
		/* Enable interrupts. */
		writel(BM_BCH_CTRL_COMPLETE_IRQ_EN,
		       r->bch_regs + HW_BCH_CTRL_SET);
	}

	if(!gpmikeepclocked)
		gpmi_disable_clk(this);
	return 0;
err_out:
	return ret;
}

/* Converts time in nanoseconds to cycles. */
static unsigned int ns_to_cycles(unsigned int time,
			unsigned int period, unsigned int min)
{
	unsigned int k;

	k = (time + period - 1) / period;
	return max(k, min);
}

#define DEF_MIN_PROP_DELAY	5
#define DEF_MAX_PROP_DELAY	9
/* Apply timing to current hardware conditions. */
static int gpmi_nfc_compute_hardware_timing(struct gpmi_nand_data *this,
					struct gpmi_nfc_hardware_timing *hw)
{
	struct timing_threshod *nfc = &timing_default_threshold;
	struct resources *r = &this->resources;
	struct nand_chip *nand = &this->nand;
	struct nand_timing target = this->timing;
	bool improved_timing_is_available;
	unsigned long clock_frequency_in_hz;
	unsigned int clock_period_in_ns;
	bool dll_use_half_periods;
	unsigned int dll_delay_shift;
	unsigned int max_sample_delay_in_ns;
	unsigned int address_setup_in_cycles;
	unsigned int data_setup_in_ns;
	unsigned int data_setup_in_cycles;
	unsigned int data_hold_in_cycles;
	int ideal_sample_delay_in_ns;
	unsigned int sample_delay_factor;
	int tEYE;
	unsigned int min_prop_delay_in_ns = DEF_MIN_PROP_DELAY;
	unsigned int max_prop_delay_in_ns = DEF_MAX_PROP_DELAY;

	/*
	 * If there are multiple chips, we need to relax the timings to allow
	 * for signal distortion due to higher capacitance.
	 */
	if (nand->numchips > 2) {
		target.data_setup_in_ns    += 10;
		target.data_hold_in_ns     += 10;
		target.address_setup_in_ns += 10;
	} else if (nand->numchips > 1) {
		target.data_setup_in_ns    += 5;
		target.data_hold_in_ns     += 5;
		target.address_setup_in_ns += 5;
	}

	/* Check if improved timing information is available. */
	improved_timing_is_available =
		(target.tREA_in_ns  >= 0) &&
		(target.tRLOH_in_ns >= 0) &&
		(target.tRHOH_in_ns >= 0);

	/* Inspect the clock. */
	nfc->clock_frequency_in_hz = clk_get_rate(r->clock[0]);
	clock_frequency_in_hz = nfc->clock_frequency_in_hz;
	clock_period_in_ns    = NSEC_PER_SEC / clock_frequency_in_hz;

	/*
	 * The NFC quantizes setup and hold parameters in terms of clock cycles.
	 * Here, we quantize the setup and hold timing parameters to the
	 * next-highest clock period to make sure we apply at least the
	 * specified times.
	 *
	 * For data setup and data hold, the hardware interprets a value of zero
	 * as the largest possible delay. This is not what's intended by a zero
	 * in the input parameter, so we impose a minimum of one cycle.
	 */
	data_setup_in_cycles    = ns_to_cycles(target.data_setup_in_ns,
							clock_period_in_ns, 1);
	data_hold_in_cycles     = ns_to_cycles(target.data_hold_in_ns,
							clock_period_in_ns, 1);
	address_setup_in_cycles = ns_to_cycles(target.address_setup_in_ns,
							clock_period_in_ns, 0);

	/*
	 * The clock's period affects the sample delay in a number of ways:
	 *
	 * (1) The NFC HAL tells us the maximum clock period the sample delay
	 *     DLL can tolerate. If the clock period is greater than half that
	 *     maximum, we must configure the DLL to be driven by half periods.
	 *
	 * (2) We need to convert from an ideal sample delay, in ns, to a
	 *     "sample delay factor," which the NFC uses. This factor depends on
	 *     whether we're driving the DLL with full or half periods.
	 *     Paraphrasing the reference manual:
	 *
	 *         AD = SDF x 0.125 x RP
	 *
	 * where:
	 *
	 *     AD   is the applied delay, in ns.
	 *     SDF  is the sample delay factor, which is dimensionless.
	 *     RP   is the reference period, in ns, which is a full clock period
	 *          if the DLL is being driven by full periods, or half that if
	 *          the DLL is being driven by half periods.
	 *
	 * Let's re-arrange this in a way that's more useful to us:
	 *
	 *                        8
	 *         SDF  =  AD x ----
	 *                       RP
	 *
	 * The reference period is either the clock period or half that, so this
	 * is:
	 *
	 *                        8       AD x DDF
	 *         SDF  =  AD x -----  =  --------
	 *                      f x P        P
	 *
	 * where:
	 *
	 *       f  is 1 or 1/2, depending on how we're driving the DLL.
	 *       P  is the clock period.
	 *     DDF  is the DLL Delay Factor, a dimensionless value that
	 *          incorporates all the constants in the conversion.
	 *
	 * DDF will be either 8 or 16, both of which are powers of two. We can
	 * reduce the cost of this conversion by using bit shifts instead of
	 * multiplication or division. Thus:
	 *
	 *                 AD << DDS
	 *         SDF  =  ---------
	 *                     P
	 *
	 *     or
	 *
	 *         AD  =  (SDF >> DDS) x P
	 *
	 * where:
	 *
	 *     DDS  is the DLL Delay Shift, the logarithm to base 2 of the DDF.
	 */
	if (clock_period_in_ns > (nfc->max_dll_clock_period_in_ns >> 1)) {
		dll_use_half_periods = true;
		dll_delay_shift      = 3 + 1;
	} else {
		dll_use_half_periods = false;
		dll_delay_shift      = 3;
	}

	/*
	 * Compute the maximum sample delay the NFC allows, under current
	 * conditions. If the clock is running too slowly, no sample delay is
	 * possible.
	 */
	if (clock_period_in_ns > nfc->max_dll_clock_period_in_ns)
		max_sample_delay_in_ns = 0;
	else {
		/*
		 * Compute the delay implied by the largest sample delay factor
		 * the NFC allows.
		 */
		max_sample_delay_in_ns =
			(nfc->max_sample_delay_factor * clock_period_in_ns) >>
								dll_delay_shift;

		/*
		 * Check if the implied sample delay larger than the NFC
		 * actually allows.
		 */
		if (max_sample_delay_in_ns > nfc->max_dll_delay_in_ns)
			max_sample_delay_in_ns = nfc->max_dll_delay_in_ns;
	}

	/*
	 * Check if improved timing information is available. If not, we have to
	 * use a less-sophisticated algorithm.
	 */
	if (!improved_timing_is_available) {
		/*
		 * Fold the read setup time required by the NFC into the ideal
		 * sample delay.
		 */
		ideal_sample_delay_in_ns = target.gpmi_sample_delay_in_ns +
						nfc->internal_data_setup_in_ns;

		/*
		 * The ideal sample delay may be greater than the maximum
		 * allowed by the NFC. If so, we can trade off sample delay time
		 * for more data setup time.
		 *
		 * In each iteration of the following loop, we add a cycle to
		 * the data setup time and subtract a corresponding amount from
		 * the sample delay until we've satisified the constraints or
		 * can't do any better.
		 */
		while ((ideal_sample_delay_in_ns > max_sample_delay_in_ns) &&
			(data_setup_in_cycles < nfc->max_data_setup_cycles)) {

			data_setup_in_cycles++;
			ideal_sample_delay_in_ns -= clock_period_in_ns;

			if (ideal_sample_delay_in_ns < 0)
				ideal_sample_delay_in_ns = 0;

		}

		/*
		 * Compute the sample delay factor that corresponds most closely
		 * to the ideal sample delay. If the result is too large for the
		 * NFC, use the maximum value.
		 *
		 * Notice that we use the ns_to_cycles function to compute the
		 * sample delay factor. We do this because the form of the
		 * computation is the same as that for calculating cycles.
		 */
		sample_delay_factor =
			ns_to_cycles(
				ideal_sample_delay_in_ns << dll_delay_shift,
							clock_period_in_ns, 0);

		if (sample_delay_factor > nfc->max_sample_delay_factor)
			sample_delay_factor = nfc->max_sample_delay_factor;

		/* Skip to the part where we return our results. */
		goto return_results;
	}

	/*
	 * If control arrives here, we have more detailed timing information,
	 * so we can use a better algorithm.
	 */

	/*
	 * Fold the read setup time required by the NFC into the maximum
	 * propagation delay.
	 */
	max_prop_delay_in_ns += nfc->internal_data_setup_in_ns;

	/*
	 * Earlier, we computed the number of clock cycles required to satisfy
	 * the data setup time. Now, we need to know the actual nanoseconds.
	 */
	data_setup_in_ns = clock_period_in_ns * data_setup_in_cycles;

	/*
	 * Compute tEYE, the width of the data eye when reading from the NAND
	 * Flash. The eye width is fundamentally determined by the data setup
	 * time, perturbed by propagation delays and some characteristics of the
	 * NAND Flash device.
	 *
	 * start of the eye = max_prop_delay + tREA
	 * end of the eye   = min_prop_delay + tRHOH + data_setup
	 */
	tEYE = (int)min_prop_delay_in_ns + (int)target.tRHOH_in_ns +
							(int)data_setup_in_ns;

	tEYE -= (int)max_prop_delay_in_ns + (int)target.tREA_in_ns;

	/*
	 * The eye must be open. If it's not, we can try to open it by
	 * increasing its main forcer, the data setup time.
	 *
	 * In each iteration of the following loop, we increase the data setup
	 * time by a single clock cycle. We do this until either the eye is
	 * open or we run into NFC limits.
	 */
	while ((tEYE <= 0) &&
			(data_setup_in_cycles < nfc->max_data_setup_cycles)) {
		/* Give a cycle to data setup. */
		data_setup_in_cycles++;
		/* Synchronize the data setup time with the cycles. */
		data_setup_in_ns += clock_period_in_ns;
		/* Adjust tEYE accordingly. */
		tEYE += clock_period_in_ns;
	}

	/*
	 * When control arrives here, the eye is open. The ideal time to sample
	 * the data is in the center of the eye:
	 *
	 *     end of the eye + start of the eye
	 *     ---------------------------------  -  data_setup
	 *                    2
	 *
	 * After some algebra, this simplifies to the code immediately below.
	 */
	ideal_sample_delay_in_ns =
		((int)max_prop_delay_in_ns +
			(int)target.tREA_in_ns +
				(int)min_prop_delay_in_ns +
					(int)target.tRHOH_in_ns -
						(int)data_setup_in_ns) >> 1;

	/*
	 * The following figure illustrates some aspects of a NAND Flash read:
	 *
	 *
	 *           __                   _____________________________________
	 * RDN         \_________________/
	 *
	 *                                         <---- tEYE ----->
	 *                                        /-----------------\
	 * Read Data ----------------------------<                   >---------
	 *                                        \-----------------/
	 *             ^                 ^                 ^              ^
	 *             |                 |                 |              |
	 *             |<--Data Setup -->|<--Delay Time -->|              |
	 *             |                 |                 |              |
	 *             |                 |                                |
	 *             |                 |<--   Quantized Delay Time   -->|
	 *             |                 |                                |
	 *
	 *
	 * We have some issues we must now address:
	 *
	 * (1) The *ideal* sample delay time must not be negative. If it is, we
	 *     jam it to zero.
	 *
	 * (2) The *ideal* sample delay time must not be greater than that
	 *     allowed by the NFC. If it is, we can increase the data setup
	 *     time, which will reduce the delay between the end of the data
	 *     setup and the center of the eye. It will also make the eye
	 *     larger, which might help with the next issue...
	 *
	 * (3) The *quantized* sample delay time must not fall either before the
	 *     eye opens or after it closes (the latter is the problem
	 *     illustrated in the above figure).
	 */

	/* Jam a negative ideal sample delay to zero. */
	if (ideal_sample_delay_in_ns < 0)
		ideal_sample_delay_in_ns = 0;

	/*
	 * Extend the data setup as needed to reduce the ideal sample delay
	 * below the maximum permitted by the NFC.
	 */
	while ((ideal_sample_delay_in_ns > max_sample_delay_in_ns) &&
			(data_setup_in_cycles < nfc->max_data_setup_cycles)) {

		/* Give a cycle to data setup. */
		data_setup_in_cycles++;
		/* Synchronize the data setup time with the cycles. */
		data_setup_in_ns += clock_period_in_ns;
		/* Adjust tEYE accordingly. */
		tEYE += clock_period_in_ns;

		/*
		 * Decrease the ideal sample delay by one half cycle, to keep it
		 * in the middle of the eye.
		 */
		ideal_sample_delay_in_ns -= (clock_period_in_ns >> 1);

		/* Jam a negative ideal sample delay to zero. */
		if (ideal_sample_delay_in_ns < 0)
			ideal_sample_delay_in_ns = 0;
	}

	/*
	 * Compute the sample delay factor that corresponds to the ideal sample
	 * delay. If the result is too large, then use the maximum allowed
	 * value.
	 *
	 * Notice that we use the ns_to_cycles function to compute the sample
	 * delay factor. We do this because the form of the computation is the
	 * same as that for calculating cycles.
	 */
	sample_delay_factor =
		ns_to_cycles(ideal_sample_delay_in_ns << dll_delay_shift,
							clock_period_in_ns, 0);

	if (sample_delay_factor > nfc->max_sample_delay_factor)
		sample_delay_factor = nfc->max_sample_delay_factor;

	/*
	 * These macros conveniently encapsulate a computation we'll use to
	 * continuously evaluate whether or not the data sample delay is inside
	 * the eye.
	 */
	#define IDEAL_DELAY  ((int) ideal_sample_delay_in_ns)

	#define QUANTIZED_DELAY  \
		((int) ((sample_delay_factor * clock_period_in_ns) >> \
							dll_delay_shift))

	#define DELAY_ERROR  (abs(QUANTIZED_DELAY - IDEAL_DELAY))

	#define SAMPLE_IS_NOT_WITHIN_THE_EYE  (DELAY_ERROR > (tEYE >> 1))

	/*
	 * While the quantized sample time falls outside the eye, reduce the
	 * sample delay or extend the data setup to move the sampling point back
	 * toward the eye. Do not allow the number of data setup cycles to
	 * exceed the maximum allowed by the NFC.
	 */
	while (SAMPLE_IS_NOT_WITHIN_THE_EYE &&
			(data_setup_in_cycles < nfc->max_data_setup_cycles)) {
		/*
		 * If control arrives here, the quantized sample delay falls
		 * outside the eye. Check if it's before the eye opens, or after
		 * the eye closes.
		 */
		if (QUANTIZED_DELAY > IDEAL_DELAY) {
			/*
			 * If control arrives here, the quantized sample delay
			 * falls after the eye closes. Decrease the quantized
			 * delay time and then go back to re-evaluate.
			 */
			if (sample_delay_factor != 0)
				sample_delay_factor--;
			continue;
		}

		/*
		 * If control arrives here, the quantized sample delay falls
		 * before the eye opens. Shift the sample point by increasing
		 * data setup time. This will also make the eye larger.
		 */

		/* Give a cycle to data setup. */
		data_setup_in_cycles++;
		/* Synchronize the data setup time with the cycles. */
		data_setup_in_ns += clock_period_in_ns;
		/* Adjust tEYE accordingly. */
		tEYE += clock_period_in_ns;

		/*
		 * Decrease the ideal sample delay by one half cycle, to keep it
		 * in the middle of the eye.
		 */
		ideal_sample_delay_in_ns -= (clock_period_in_ns >> 1);

		/* ...and one less period for the delay time. */
		ideal_sample_delay_in_ns -= clock_period_in_ns;

		/* Jam a negative ideal sample delay to zero. */
		if (ideal_sample_delay_in_ns < 0)
			ideal_sample_delay_in_ns = 0;

		/*
		 * We have a new ideal sample delay, so re-compute the quantized
		 * delay.
		 */
		sample_delay_factor =
			ns_to_cycles(
				ideal_sample_delay_in_ns << dll_delay_shift,
							clock_period_in_ns, 0);

		if (sample_delay_factor > nfc->max_sample_delay_factor)
			sample_delay_factor = nfc->max_sample_delay_factor;
	}

	/* Control arrives here when we're ready to return our results. */
return_results:
	hw->data_setup_in_cycles    = data_setup_in_cycles;
	hw->data_hold_in_cycles     = data_hold_in_cycles;
	hw->address_setup_in_cycles = address_setup_in_cycles;
	hw->use_half_periods        = dll_use_half_periods;
	hw->sample_delay_factor     = sample_delay_factor;
	hw->device_busy_timeout     = GPMI_DEFAULT_BUSY_TIMEOUT;
	hw->wrn_dly_sel             = BV_GPMI_CTRL1_WRN_DLY_SEL_4_TO_8NS;

	/* Return success. */
	return 0;
}

/*
 * <1> Firstly, we should know what's the GPMI-clock means.
 *     The GPMI-clock is the internal clock in the gpmi nand controller.
 *     If you set 100MHz to gpmi nand controller, the GPMI-clock's period
 *     is 10ns. Mark the GPMI-clock's period as GPMI-clock-period.
 *
 * <2> Secondly, we should know what's the frequency on the nand chip pins.
 *     The frequency on the nand chip pins is derived from the GPMI-clock.
 *     We can get it from the following equation:
 *
 *         F = G / (DS + DH)
 *
 *         F  : the frequency on the nand chip pins.
 *         G  : the GPMI clock, such as 100MHz.
 *         DS : GPMI_HW_GPMI_TIMING0:DATA_SETUP
 *         DH : GPMI_HW_GPMI_TIMING0:DATA_HOLD
 *
 * <3> Thirdly, when the frequency on the nand chip pins is above 33MHz,
 *     the nand EDO(extended Data Out) timing could be applied.
 *     The GPMI implements a feedback read strobe to sample the read data.
 *     The feedback read strobe can be delayed to support the nand EDO timing
 *     where the read strobe may deasserts before the read data is valid, and
 *     read data is valid for some time after read strobe.
 *
 *     The following figure illustrates some aspects of a NAND Flash read:
 *
 *                   |<---tREA---->|
 *                   |             |
 *                   |         |   |
 *                   |<--tRP-->|   |
 *                   |         |   |
 *                  __          ___|__________________________________
 *     RDN            \________/   |
 *                                 |
 *                                 /---------\
 *     Read Data    --------------<           >---------
 *                                 \---------/
 *                                |     |
 *                                |<-D->|
 *     FeedbackRDN  ________             ____________
 *                          \___________/
 *
 *          D stands for delay, set in the HW_GPMI_CTRL1:RDN_DELAY.
 *
 *
 * <4> Now, we begin to describe how to compute the right RDN_DELAY.
 *
 *  4.1) From the aspect of the nand chip pins:
 *        Delay = (tREA + C - tRP)               {1}
 *
 *        tREA : the maximum read access time. From the ONFI nand standards,
 *               we know that tREA is 16ns in mode 5, tREA is 20ns is mode 4.
 *               Please check it in : www.onfi.org
 *        C    : a constant for adjust the delay. default is 4.
 *        tRP  : the read pulse width.
 *               Specified by the HW_GPMI_TIMING0:DATA_SETUP:
 *                    tRP = (GPMI-clock-period) * DATA_SETUP
 *
 *  4.2) From the aspect of the GPMI nand controller:
 *         Delay = RDN_DELAY * 0.125 * RP        {2}
 *
 *         RP   : the DLL reference period.
 *            if (GPMI-clock-period > DLL_THRETHOLD)
 *                   RP = GPMI-clock-period / 2;
 *            else
 *                   RP = GPMI-clock-period;
 *
 *            Set the HW_GPMI_CTRL1:HALF_PERIOD if GPMI-clock-period
 *            is greater DLL_THRETHOLD. In other SOCs, the DLL_THRETHOLD
 *            is 16ns, but in mx6q, we use 12ns.
 *
 *  4.3) since {1} equals {2}, we get:
 *
 *                    (tREA + 4 - tRP) * 8
 *         RDN_DELAY = ---------------------     {3}
 *                           RP
 *
 *  4.4) We only support the fastest asynchronous mode of ONFI nand.
 *       For some ONFI nand, the mode 4 is the fastest mode;
 *       while for some ONFI nand, the mode 5 is the fastest mode.
 *       So we only support the mode 4 and mode 5. It is no need to
 *       support other modes.
 */
static void gpmi_compute_edo_timing(struct gpmi_nand_data *this,
			struct gpmi_nfc_hardware_timing *hw)
{
	struct resources *r = &this->resources;
	unsigned long rate = clk_get_rate(r->clock[0]);
	int mode = this->timing_mode;
	int dll_threshold = this->devdata->max_chain_delay;
	unsigned long delay;
	unsigned long clk_period;
	int t_rea;
	int c = 4;
	int t_rp;
	int rp;

	/*
	 * [1] for GPMI_HW_GPMI_TIMING0:
	 *     The async mode requires 40MHz for mode 4, 50MHz for mode 5.
	 *     The GPMI can support 100MHz at most. So if we want to
	 *     get the 40MHz or 50MHz, we have to set DS=1, DH=1.
	 *     Set the ADDRESS_SETUP to 0 in mode 4.
	 */
	hw->data_setup_in_cycles = 1;
	hw->data_hold_in_cycles = 1;
	hw->address_setup_in_cycles = ((mode == 5) ? 1 : 0);

	/* [2] for GPMI_HW_GPMI_TIMING1 */
	hw->device_busy_timeout = 0x9000;

	/* [3] for GPMI_HW_GPMI_CTRL1 */
	hw->wrn_dly_sel = BV_GPMI_CTRL1_WRN_DLY_SEL_NO_DELAY;

	/*
	 * Enlarge 10 times for the numerator and denominator in {3}.
	 * This make us to get more accurate result.
	 */
	clk_period = NSEC_PER_SEC / (rate / 10);
	dll_threshold *= 10;
	t_rea = ((mode == 5) ? 16 : 20) * 10;
	c *= 10;

	t_rp = clk_period * 1; /* DATA_SETUP is 1 */

	if (clk_period > dll_threshold) {
		hw->use_half_periods = 1;
		rp = clk_period / 2;
	} else {
		hw->use_half_periods = 0;
		rp = clk_period;
	}

	/*
	 * Multiply the numerator with 10, we could do a round off:
	 *      7.8 round up to 8; 7.4 round down to 7.
	 */
	delay  = (((t_rea + c - t_rp) * 8) * 10) / rp;
	delay = (delay + 5) / 10;

	hw->sample_delay_factor = delay;
}

static int enable_edo_mode(struct gpmi_nand_data *this, int mode)
{
	struct nand_chip *nand = &this->nand;
	struct mtd_info	 *mtd = &this->mtd;
	uint8_t *feature;
	unsigned long rate;
	int ret;

	feature = kzalloc(ONFI_SUBFEATURE_PARAM_LEN, GFP_KERNEL);
	if (!feature)
		return -ENOMEM;

	nand->select_chip(mtd, 0);

	/* [1] send SET FEATURE commond to NAND */
	feature[0] = mode;
	ret = nand->onfi_set_features(mtd, nand,
				ONFI_FEATURE_ADDR_TIMING_MODE, feature);
	if (ret)
		goto err_out;

	/* [2] send GET FEATURE command to double-check the timing mode */
	memset(feature, 0, ONFI_SUBFEATURE_PARAM_LEN);
	ret = nand->onfi_get_features(mtd, nand,
				ONFI_FEATURE_ADDR_TIMING_MODE, feature);
	if (ret || feature[0] != mode)
		goto err_out;

	nand->select_chip(mtd, -1);

	/* [3] set the main IO clock, 100MHz for mode 5, 80MHz for mode 4. */
	rate = (mode == 5) ? 100000000 : 80000000;
	gpmi_clk_set_rate(this, rate);

	/* Let the gpmi_begin() re-compute the timing again. */
	this->flags &= ~GPMI_TIMING_INIT_OK;

	this->flags |= GPMI_ASYNC_EDO_ENABLED;
	this->timing_mode = mode;
	kfree(feature);
#if IS_ENABLED(CONFIG_MTD_NAND_VLOW_HANDLER)
	/* skip the following message during a flash reset in vlow condition */
	if(vlow_condition == VLOW_CONDITION_VOLTAGE_OK)
#endif
		dev_info(this->dev, "enable the asynchronous EDO mode %d\n", mode);
	return 0;

err_out:
	nand->select_chip(mtd, -1);
	kfree(feature);
	dev_err(this->dev, "mode:%d ,failed in set feature.\n", mode);
	return -EINVAL;
}

int gpmi_extra_init(struct gpmi_nand_data *this)
{
	struct nand_chip *chip = &this->nand;

	/* Enable the asynchronous EDO feature. */
	if (GPMI_IS_MX6(this) && chip->onfi_version) {
		int mode = onfi_get_async_timing_mode(chip);

		/* We only support the timing mode 4 and mode 5. */
		if (mode & ONFI_TIMING_MODE_5)
			mode = 5;
		else if (mode & ONFI_TIMING_MODE_4)
			mode = 4;
		else
			return 0;

		return enable_edo_mode(this, mode);
	}
	return 0;
}

#if IS_ENABLED(CONFIG_MTD_NAND_VLOW_HANDLER)
int gpmi_flash_reinit(struct gpmi_nand_data *this)
{
	/* make sure to also reset the gpmi clock to a save default value */
	if (GPMI_IS_MX6Q(this))
		gpmi_clk_set_rate(this, 22000000);

	this->flags &= ~(GPMI_ASYNC_EDO_ENABLED | GPMI_TIMING_INIT_OK | GPMI_TIMING_FAST);

	this->page_cached       = -1; /* invalidate page cache */
	this->page_loaded       = -1; /* invalidate page register */
	this->page_offset       = -1; /* invalidate page offset */

	return gpmi_extra_init(this);
}
#endif

static void gpmi_apply_timing(struct gpmi_nand_data *this,
			      struct gpmi_nfc_hardware_timing *hw) {

	struct resources *r = &this->resources;
	struct timing_threshod *nfc = &timing_default_threshold;
	unsigned long clock_frequency_in_hz;
	unsigned int clock_period_in_ns;
	int changed = 0;
	
	if(gpmifrequency>0) {
		if (GPMI_IS_MX6Q(this)) {
			gpmi_clk_set_rate(this, gpmifrequency*1000000);
		}
		changed = 1;
	}

	nfc->clock_frequency_in_hz = clk_get_rate(r->clock[0]);
	clock_frequency_in_hz = nfc->clock_frequency_in_hz;
	clock_period_in_ns    = NSEC_PER_SEC / clock_frequency_in_hz;

	if(gpmidatasetup!=-1) {
		this->timing.data_setup_in_ns = gpmidatasetup;
		hw->data_setup_in_cycles = ns_to_cycles(gpmidatasetup,
							clock_period_in_ns, 1);
		changed = 1;
	}
	
	if(gpmidatahold!=-1) {
		this->timing.data_hold_in_ns = gpmidatahold;
		hw->data_hold_in_cycles = ns_to_cycles(gpmidatahold,
						       clock_period_in_ns, 1);
		changed = 1;
	}
	
	if(gpmiaddresssetup!=-1) {
		this->timing.address_setup_in_ns = gpmiaddresssetup;
		hw->address_setup_in_cycles = ns_to_cycles(gpmiaddresssetup,
							   clock_period_in_ns, 0);
		changed = 1;
	}
	
	if(changed) {
		printk(KERN_INFO "Applying timing DS=%ins DH=%ins AS=%ins enfc_clk=%iMhz (%i-%i-%i)\n",
		       gpmidatasetup,
		       gpmidatahold,
		       gpmiaddresssetup,
		       gpmifrequency,
		       hw->data_setup_in_cycles,
		       hw->data_hold_in_cycles,
		       hw->address_setup_in_cycles);
	}
}

static void gpmi_apply_erasethreshold(struct gpmi_nand_data *this) {

	struct resources *r = &this->resources;
	PFLASHINFOEXT_SSW params = this->custom_params;
	unsigned int erasethreshold_current;

	/* try kernel boot option erasethreshold, first */
	if(gpmierasethreshold!=-1) {
		erasethreshold_current = (gpmierasethreshold*this->bch_geometry.ecc_strength)/100;
		printk(KERN_INFO "Applying boot time defined BCH erase threshold (%i bit).\n",erasethreshold_current);
		writel(erasethreshold_current, r->bch_regs + HW_BCH_MODE);
		return;
	}

	/* try preset value erasethreshold, second */
	if(bch_mode_preset!=0) {
		printk(KERN_INFO "Applying preset BCH erase threshold (%i bit).\n",bch_mode_preset);
		writel(bch_mode_preset, r->bch_regs + HW_BCH_MODE);
		return;
	}

	/* try custom table erasethreshold, third */
	if(params) {
		if(params->bMaxBitFlipsForEmptyPage!=-1) {
			printk(KERN_INFO "Applying custom table BCH erase threshold (%i bit).\n",params->bMaxBitFlipsForEmptyPage);
			writel(params->bMaxBitFlipsForEmptyPage, r->bch_regs + HW_BCH_MODE);
		}
		return;
	}

	/* as last resort, fall back to a default value */
	erasethreshold_current = ERASETHRESHOLD_DEFAULT*this->bch_geometry.ecc_strength/100;
	printk(KERN_INFO "Applying default BCH erase threshold (%i bit).\n",erasethreshold_current);
	writel(erasethreshold_current, r->bch_regs + HW_BCH_MODE);
}

static void gpmi_apply_scrubthreshold(struct gpmi_nand_data *this) {

	PFLASHINFOEXT_SSW params = this->custom_params;

	/* try kernel boot option scrubthreshold, first */
	if(gpmiscrubthreshold!=-1) {
		this->scrubthreshold = (gpmiscrubthreshold*this->bch_geometry.ecc_strength)/100;
		printk(KERN_INFO "Applying boot time defined BCH scrub threshold (%i bit).\n",this->scrubthreshold);
		return;
	}

	/* try custom table scrubthreshold, third */
	if(params) {
		if(params->bMaxBitFlipsForUsedPage!=-1) {
			this->scrubthreshold = params->bMaxBitFlipsForEmptyPage;
			printk(KERN_INFO "Applying custom table BCH scrub threshold (%i bit).\n",this->scrubthreshold);
		}
		return;
	}

	/* as last resort, fall back to a default value */
	this->scrubthreshold = SCRUBTHRESHOLD_DEFAULT*this->bch_geometry.ecc_strength/100;
	printk(KERN_INFO "Applying default BCH scrub threshold (%i bit).\n",this->scrubthreshold);
}

/* Begin the I/O */
void gpmi_begin(struct gpmi_nand_data *this)
{
	struct resources *r = &this->resources;
	void __iomem *gpmi_regs = r->gpmi_regs;
	unsigned int   clock_period_in_ns;
	uint32_t       reg;
	unsigned int   dll_wait_time_in_us;
	struct gpmi_nfc_hardware_timing  hw;
	int ret;

	if(!gpmikeepclocked) {
		/* Enable the clock. */
		ret = gpmi_enable_clk(this);
		if (ret) {
			dev_err(this->dev, "We failed in enable the clk\n");
			goto err_out;
		}
	}

	/* Only initialize the timing once */
	if (this->flags & GPMI_TIMING_INIT_OK)
		return;
	this->flags |= GPMI_TIMING_INIT_OK;

	if (this->flags & GPMI_ASYNC_EDO_ENABLED)
		gpmi_compute_edo_timing(this, &hw);
	else
		gpmi_nfc_compute_hardware_timing(this, &hw);

	if (this->flags & GPMI_TIMING_FAST) {

		/* over-write AS, DS & DH with manual values, if present */ 
		gpmi_apply_timing(this, &hw);

		/* apply erase and scrub thresholds */ 
		gpmi_apply_erasethreshold(this);
		gpmi_apply_scrubthreshold(this);
	}

	/* [1] Set HW_GPMI_TIMING0 */
	reg = BF_GPMI_TIMING0_ADDRESS_SETUP(hw.address_setup_in_cycles) |
		BF_GPMI_TIMING0_DATA_HOLD(hw.data_hold_in_cycles)         |
		BF_GPMI_TIMING0_DATA_SETUP(hw.data_setup_in_cycles);

	if((this->flags & GPMI_TIMING_FAST) && bch_mode_preset && (manualtiming==0)) {
		reg = gpmi_timing0_preset;
		printk(KERN_INFO "Applying preset GPMI_TIMING0 = %08x\n",reg);
	}
	writel(reg, gpmi_regs + HW_GPMI_TIMING0);

	/* [2] Set HW_GPMI_TIMING1 */
	writel(BF_GPMI_TIMING1_BUSY_TIMEOUT(hw.device_busy_timeout),
		gpmi_regs + HW_GPMI_TIMING1);

	if((this->flags & GPMI_TIMING_FAST) && bch_mode_preset) {
		/* DLL_ENABLE must be set to 0 when setting RDN_DELAY or HALF_PERIOD. */
		writel(BM_GPMI_CTRL1_DLL_ENABLE, gpmi_regs + HW_GPMI_CTRL1_CLR);

		reg = gpmi_ctrl1_preset;
		printk(KERN_INFO "Applying preset GPMI_CTRL1 = %08x\n",reg);

		/* write ctrl1, except dll_enable */
		writel(reg & ~(BM_GPMI_CTRL1_DLL_ENABLE), gpmi_regs + HW_GPMI_CTRL1);
		goto dll_enable;
	}

	/* [3] The following code is to set the HW_GPMI_CTRL1. */

	/* Set the WRN_DLY_SEL */
	writel(BM_GPMI_CTRL1_WRN_DLY_SEL, gpmi_regs + HW_GPMI_CTRL1_CLR);
	writel(BF_GPMI_CTRL1_WRN_DLY_SEL(hw.wrn_dly_sel),
					gpmi_regs + HW_GPMI_CTRL1_SET);

	/* DLL_ENABLE must be set to 0 when setting RDN_DELAY or HALF_PERIOD. */
	writel(BM_GPMI_CTRL1_DLL_ENABLE, gpmi_regs + HW_GPMI_CTRL1_CLR);

	/* Clear out the DLL control fields. */
	reg = BM_GPMI_CTRL1_RDN_DELAY | BM_GPMI_CTRL1_HALF_PERIOD;
	writel(reg, gpmi_regs + HW_GPMI_CTRL1_CLR);

	/* If no sample delay is called for, return immediately. */
	if (!hw.sample_delay_factor)
		goto next_pass_fast_timing;

	/* Set RDN_DELAY or HALF_PERIOD. */
	reg = ((hw.use_half_periods) ? BM_GPMI_CTRL1_HALF_PERIOD : 0)
		| BF_GPMI_CTRL1_RDN_DELAY(hw.sample_delay_factor);

	writel(reg, gpmi_regs + HW_GPMI_CTRL1_SET);

dll_enable:
	/* At last, we enable the DLL. */
	writel(BM_GPMI_CTRL1_DLL_ENABLE, gpmi_regs + HW_GPMI_CTRL1_SET);

	/*
	 * After we enable the GPMI DLL, we have to wait 64 clock cycles before
	 * we can use the GPMI. Calculate the amount of time we need to wait,
	 * in microseconds.
	 */
	clock_period_in_ns = NSEC_PER_SEC / clk_get_rate(r->clock[0]);
	dll_wait_time_in_us = (clock_period_in_ns * 64) / 1000;

	if (!dll_wait_time_in_us)
		dll_wait_time_in_us = 1;

	/* Wait for the DLL to settle. */
	udelay(dll_wait_time_in_us);

next_pass_fast_timing:
	/* wait for second pass to activate fast timing:
	   the first pass needs a slow timing for setup */
	this->flags |= GPMI_TIMING_FAST;

err_out:
	return;
}

void gpmi_end(struct gpmi_nand_data *this)
{
	if(!gpmikeepclocked)
		gpmi_disable_clk(this);
}

/* Clears a BCH interrupt. */
void gpmi_clear_bch(struct gpmi_nand_data *this)
{
	struct resources *r = &this->resources;
	writel(BM_BCH_CTRL_COMPLETE_IRQ, r->bch_regs + HW_BCH_CTRL_CLR);
}

/* Returns the Ready/Busy status of the given chip. */
int gpmi_is_ready(struct gpmi_nand_data *this, unsigned chip)
{
	struct resources *r = &this->resources;
	uint32_t mask = 0;
	uint32_t reg = 0;

#if IS_ENABLED(CONFIG_MTD_NAND_VLOW_HANDLER)
	/* if a vlow condition occurs while waiting for an erase to be finished, bail out! */
	struct nand_chip *nand = &this->nand;
	if((vlow_condition == VLOW_CONDITION_VOLTAGE_LOW) && (nand->state==FL_ERASING)) {
		return -EAGAIN;
	}
#endif

	if (GPMI_IS_MX23(this)) {
		mask = MX23_BM_GPMI_DEBUG_READY0 << chip;
		reg = readl(r->gpmi_regs + HW_GPMI_DEBUG);
	} else if (GPMI_IS_MX28(this) || GPMI_IS_MX6(this)) {
		/*
		 * In the imx6, all the ready/busy pins are bound
		 * together. So we only need to check chip 0.
		 */
		if (GPMI_IS_MX6(this))
			chip = 0;

		/* MX28 shares the same R/B register as MX6Q. */
		mask = MX28_BF_GPMI_STAT_READY_BUSY(1 << chip);
		reg = readl(r->gpmi_regs + HW_GPMI_STAT);
	} else
		dev_err(this->dev, "unknow arch.\n");
	return reg & mask;
}

static inline void set_dma_type(struct gpmi_nand_data *this,
					enum dma_ops_type type)
{
	this->last_dma_type = this->dma_type;
	this->dma_type = type;
}

int gpmi_send_command(struct gpmi_nand_data *this)
{
	struct dma_chan *channel = get_dma_chan(this);
	struct dma_async_tx_descriptor *desc;
	struct scatterlist *sgl;
	int chip = this->current_chip;

	this->currentpage = -1; /* invalidate internal page cache */
	this->page_cached = -1; /* invalidate page cache */
	this->page_loaded = -1; /* invalidate page register */
	this->page_offset = -1; /* invalidate page offset */

	sgl = &this->cmd_sgl;
	sg_init_one(sgl, this->cmd_buffer, this->command_length);
	dma_map_sg(this->dev, sgl, 1, DMA_TO_DEVICE);

	desc = dmaengine_prep_slave_sg(channel, sgl, 1, DMA_TRANS_NONE, DMA_PREP_INTERRUPT |
				       DMA_FSL_CYCLE1 | DMA_FSL_CHIPSELECT(chip));
	if (!desc)
		return -EINVAL;

	set_dma_type(this, DMA_FOR_COMMAND);
	return do_dma_without_bch_irq(this, desc);
}

int gpmi_send_data(struct gpmi_nand_data *this)
{
	struct dma_async_tx_descriptor *desc;
	struct dma_chan *channel = get_dma_chan(this);
	int chip = this->current_chip;

	this->currentpage = -1; /* invalidate internal page cache */
	this->page_cached = -1; /* invalidate page cache */
	this->page_loaded = -1; /* invalidate page register */
	this->page_offset = -1; /* invalidate page offset */

	prepare_data_dma(this, DMA_TO_DEVICE);
	desc = dmaengine_prep_slave_sg(channel, &this->data_sgl, 1, DMA_MEM_TO_DEV,
				       DMA_PREP_INTERRUPT | DMA_FSL_CHIPSELECT(chip));
	if (!desc)
		return -EINVAL;

	set_dma_type(this, DMA_FOR_WRITE_DATA);
	return do_dma_without_bch_irq(this, desc);
}

int gpmi_read_data(struct gpmi_nand_data *this)
{
	struct dma_async_tx_descriptor *desc;
	struct dma_chan *channel = get_dma_chan(this);
	int chip = this->current_chip;

	this->currentpage = -1; /* invalidate internal page cache */
	this->page_cached = -1; /* invalidate page cache */
	this->page_loaded = -1; /* invalidate page register */
	this->page_offset = -1; /* invalidate page offset */

	prepare_data_dma(this, DMA_FROM_DEVICE);
	desc = dmaengine_prep_slave_sg(channel, &this->data_sgl, 1, DMA_DEV_TO_MEM,
				       DMA_PREP_INTERRUPT | DMA_FSL_CHIPSELECT(chip));
	if (!desc)
		return -EINVAL;

	set_dma_type(this, DMA_FOR_READ_DATA);
	return do_dma_without_bch_irq(this, desc);
}

int gpmi_send_page(struct gpmi_nand_data *this,
			dma_addr_t payload, dma_addr_t auxiliary)
{
	struct bch_geometry *geo = &this->bch_geometry;
	struct dma_async_tx_descriptor *desc;
	struct dma_chan *channel = get_dma_chan(this);
	int chip = this->current_chip;
	uint32_t busw;
	uint32_t page_size;
	struct scatterlist *sgl;

	bch_set_fullpagelayout(this);

	this->currentpage = -1; /* invalidate internal page cache */
	this->page_cached = -1; /* invalidate page cache */
	this->page_loaded = -1; /* invalidate page register */
	this->page_offset = -1; /* invalidate page offset */

	busw = DMA_FSL_BUSWIDTH_8;
	page_size = geo->page_size;

	sgl = &this->cmd_sgl;
	memset(sgl,0,sizeof(*sgl));
	sgl->dma_address = payload;
	sgl->offset = auxiliary;
	sgl->length = page_size;

	desc = dmaengine_prep_slave_sg(channel, sgl, 1, DMA_MEM_TO_DEV, DMA_PREP_CONTINUE |
				       DMA_FSL_BCH_ENABLE | DMA_FSL_CHIPSELECT(chip) | busw);
	if (!desc)
		return -EINVAL;

	desc = dmaengine_prep_slave_sg(channel, 0, 0, DMA_TRANS_NONE,
				       DMA_PREP_INTERRUPT | DMA_FSL_BCH_DISABLE);
	if (!desc)
		return -EINVAL;

	set_dma_type(this, DMA_FOR_WRITE_ECC_PAGE);
	return do_dma_with_bch_irq(this, desc, 1);
}

int gpmi_read_page(struct gpmi_nand_data *this,
				dma_addr_t payload, dma_addr_t auxiliary)
{
	struct bch_geometry *geo = &this->bch_geometry;
	struct dma_async_tx_descriptor *desc;
	struct dma_chan *channel = get_dma_chan(this);
	int chip = this->current_chip;
	uint32_t busw;
	uint32_t page_size;
	struct scatterlist *sgl;

	bch_set_fullpagelayout(this);

	this->currentpage = -1; /* invalidate internal page cache */
	this->page_cached = -1; /* invalidate page cache */
	this->page_loaded = -1; /* invalidate page register */
	this->page_offset = -1; /* invalidate page offset */

	busw = DMA_FSL_BUSWIDTH_8;
	page_size = geo->page_size;

	sgl = &this->cmd_sgl;
	memset(sgl,0,sizeof(*sgl));
	sgl->dma_address = payload;
	sgl->offset = auxiliary;
	sgl->length = page_size;

	desc = dmaengine_prep_slave_sg(channel, 0, 0, DMA_TRANS_NONE, DMA_PREP_CONTINUE |
				       DMA_FSL_WAIT_READY | DMA_FSL_CHIPSELECT(chip));
	if (!desc)
		return -EINVAL;

	desc = dmaengine_prep_slave_sg(channel, sgl, 1, DMA_DEV_TO_MEM, DMA_PREP_CONTINUE |
				       DMA_FSL_BCH_ENABLE | DMA_FSL_CHIPSELECT(chip) | busw);
	if (!desc)
		return -EINVAL;

	desc = dmaengine_prep_slave_sg(channel, 0, 0, DMA_TRANS_NONE,
				       DMA_PREP_INTERRUPT | DMA_FSL_BCH_DISABLE);
	if (!desc)
		return -EINVAL;

	set_dma_type(this, DMA_FOR_READ_ECC_PAGE);
	return do_dma_with_bch_irq(this, desc, 1);
}

struct dma_async_tx_descriptor* gpmi_read_pages_prepare(struct gpmi_nand_data *this,
							dma_addr_t payload, dma_addr_t auxiliary, int page, int pages, int cachelast)
{
	struct bch_geometry *nfc_geo = &this->bch_geometry;
	struct dma_chan *channel = get_dma_chan(this);
	struct dma_async_tx_descriptor *desc;
	struct scatterlist sgl;
	
	struct onebyte_cmd_s* onebyte_cmd_virt = (struct onebyte_cmd_s*)(this->workspace_virt);
	struct onebyte_cmd_s* onebyte_cmd_phys = (struct onebyte_cmd_s*)(this->workspace_phys);

	struct rw_cmd_s* rw_cmd_virt = (struct rw_cmd_s*)(this->workspace_virt+2*sizeof(struct onebyte_cmd_s));
	struct rw_cmd_s* rw_cmd_phys = (struct rw_cmd_s*)(this->workspace_phys+2*sizeof(struct onebyte_cmd_s));

	int chipcachedread = this->nand.options & NAND_CACHEDREAD;
	int cnt = pages;

	if(pages>1) {
		gpmi_nand_onebyte_cmd_prepare(&onebyte_cmd_virt[0], NAND_CMD_CACHEDREAD);
		gpmi_nand_onebyte_cmd_prepare(&onebyte_cmd_virt[1], NAND_CMD_CACHEDREAD_LAST);
	}

	bch_set_fullpagelayout(this);

	this->page_offset = -1;
	this->page_loaded = -1;

	while(cnt) {
		if(page!=this->page_cached) {
			
			/* setup read command cycle 1 and 2 buffers */
			gpmi_nand_rw_cmd_prepare(rw_cmd_virt, NAND_CMD_READ0, 0, page, NAND_CMD_READSTART);

			memset(&sgl,0,sizeof(sgl));
			sgl.dma_address = (dma_addr_t)rw_cmd_phys->cycle1;
			sgl.length = sizeof(rw_cmd_phys->cycle1);
			
			desc = dmaengine_prep_slave_sg(channel, &sgl, 1, DMA_TRANS_NONE, DMA_PREP_CONTINUE | DMA_FSL_CYCLE1);
			if (!desc) {
				goto exit_error;
			}

			memset(&sgl,0,sizeof(sgl));
			sgl.dma_address = (dma_addr_t)rw_cmd_phys->cycle2;
			sgl.length = sizeof(rw_cmd_phys->cycle2);

			desc = dmaengine_prep_slave_sg(channel, &sgl, 1, DMA_TRANS_NONE, DMA_PREP_CONTINUE | DMA_FSL_CYCLE2);
			if (!desc) {
				goto exit_error;
			}

			rw_cmd_virt++;
			rw_cmd_phys++;

			desc = dmaengine_prep_slave_sg(channel, 0, 0, DMA_TRANS_NONE, DMA_PREP_CONTINUE | DMA_FSL_WAIT_READY);
			if (!desc) {
				goto exit_error;
			}

			this->page_cached = -1;
		}

		if((pages>1) && gpmicachedread && chipcachedread) {

			memset(&sgl,0,sizeof(sgl));

			if((cnt>1) || cachelast)
				sgl.dma_address = (dma_addr_t)onebyte_cmd_phys[0].cycle;
			else
				sgl.dma_address = (dma_addr_t)onebyte_cmd_phys[1].cycle;

			sgl.length = sizeof(onebyte_cmd_phys->cycle);
			
			desc = dmaengine_prep_slave_sg(channel, &sgl, 1, DMA_TRANS_NONE, DMA_PREP_CONTINUE | DMA_FSL_CYCLE1);
			if (!desc) {
				goto exit_error;
			}

			desc = dmaengine_prep_slave_sg(channel, 0, 0, DMA_TRANS_NONE, DMA_PREP_CONTINUE | DMA_FSL_WAIT_READY);
			if (!desc) {
				goto exit_error;
			}

			if((cnt>1) || cachelast)
				this->page_cached = page+1;
			else
				this->page_cached = -1;
		}

		memset(&sgl,0,sizeof(sgl));
		sgl.dma_address = (dma_addr_t)payload;
		sgl.offset = (dma_addr_t)auxiliary;
		sgl.length = nfc_geo->page_size;

		desc = dmaengine_prep_slave_sg(channel, &sgl, 1, DMA_DEV_TO_MEM, DMA_PREP_CONTINUE | DMA_FSL_BCH_ENABLE);
		if (!desc) {
			goto exit_error;
		}

		payload += nfc_geo->payload_size;
		auxiliary += nfc_geo->auxiliary_size;

		cnt--;
		page++;
	}

	
	this->page_loaded = page-1;

	desc = dmaengine_prep_slave_sg(channel, 0, 0, DMA_TRANS_NONE, DMA_PREP_INTERRUPT | DMA_FSL_BCH_DISABLE);
	if (!desc) {
		goto exit_error;
	}

	set_dma_type(this, DMA_FOR_READ_ECC_PAGES);
	return desc;

exit_error:
	this->page_cached = -1; /* invalidate page cache */
	this->page_loaded = -1; /* invalidate page register */
	this->page_offset = -1; /* beginning of full page */
	return NULL;	
}

int gpmi_read_subpages_in_page(struct gpmi_nand_data *this,
			       dma_addr_t payload, dma_addr_t auxiliary, int page, int subpage, int subpages)
{
	struct bch_geometry *geo = &this->bch_geometry;
	struct dma_chan *channel = get_dma_chan(this);
	struct dma_async_tx_descriptor *desc;
	struct scatterlist sgl;
	int ret;

	int start = subpage;
	int stop  = start + subpages - 1;
	int M,N,O,S;
	int subpage_and_syndrom_size = geo->ecc_chunk_size + (geo->ecc_strength * geo->gf_len) / 8;

	M = (start==0) ? geo->metadata_size:0; /* meta data */
	N = stop-start; /* number of DATAN subpages (DATA0 subpage will always be transfered) */
	O = start * subpage_and_syndrom_size + ((start!=0) ? geo->metadata_size:0); /* offset into the page */
	S = M+(stop-start+1)*subpage_and_syndrom_size; /* number of bytes to transfer */

	bch_set_layout(this, M, N, S);
	
	if(page!=this->page_loaded) {

		if(page!=this->page_cached) {
			struct rw_cmd_s* rw_cmd_virt = (struct rw_cmd_s*)(this->workspace_virt);
			struct rw_cmd_s* rw_cmd_phys = (struct rw_cmd_s*)(this->workspace_phys);
			
			/* setup read command cycle 1 and 2 buffers */
			gpmi_nand_rw_cmd_prepare(rw_cmd_virt, NAND_CMD_READ0, O, page, NAND_CMD_READSTART);

			memset(&sgl,0,sizeof(sgl));
			sgl.dma_address = (dma_addr_t)rw_cmd_phys->cycle1;
			sgl.length = sizeof(rw_cmd_phys->cycle1);
			
			desc = dmaengine_prep_slave_sg(channel, &sgl, 1, DMA_TRANS_NONE, DMA_PREP_CONTINUE | DMA_FSL_CYCLE1);
			if (!desc) {
				goto exit_error_desc;
			}

			memset(&sgl,0,sizeof(sgl));
			sgl.dma_address = (dma_addr_t)rw_cmd_phys->cycle2;
			sgl.length = sizeof(rw_cmd_phys->cycle2);

			desc = dmaengine_prep_slave_sg(channel, &sgl, 1, DMA_TRANS_NONE, DMA_PREP_CONTINUE | DMA_FSL_CYCLE2);
			if (!desc) {
				goto exit_error_desc;
			}

			desc = dmaengine_prep_slave_sg(channel, 0, 0, DMA_TRANS_NONE, DMA_PREP_CONTINUE | DMA_FSL_WAIT_READY);
			if (!desc) {
				goto exit_error_desc;
			}

			this->page_loaded = page;
			this->page_offset = O;
		}
		else {
			struct onebyte_cmd_s* onebyte_cmd_virt = (struct onebyte_cmd_s*)(this->workspace_virt);
			struct onebyte_cmd_s* onebyte_cmd_phys = (struct onebyte_cmd_s*)(this->workspace_phys);
			
			/* the page we need is already in the page cache - go get it!
			   unfortunately we can do this only once after a fullpage read,
			   because a partial read corrupts the page cache */
			gpmi_nand_onebyte_cmd_prepare(onebyte_cmd_virt, NAND_CMD_CACHEDREAD_LAST);

			memset(&sgl,0,sizeof(sgl));
			sgl.dma_address = (dma_addr_t)onebyte_cmd_phys->cycle;
			sgl.length = sizeof(onebyte_cmd_phys->cycle);

			desc = dmaengine_prep_slave_sg(channel, &sgl, 1, DMA_TRANS_NONE, DMA_PREP_CONTINUE | DMA_FSL_CYCLE1);
			if (!desc) {
				goto exit_error_desc;
			}

			desc = dmaengine_prep_slave_sg(channel, 0, 0, DMA_TRANS_NONE, DMA_PREP_CONTINUE | DMA_FSL_WAIT_READY);
			if (!desc) {
				goto exit_error_desc;
			}

			this->page_loaded = page;
			this->page_offset = 0;
		}
	}

	if(O!=this->page_offset) {
		int s = sizeof(struct onebyte_cmd_s);
		struct changereadcolumn_cmd_s* changereadcolumn_cmd_virt = (struct changereadcolumn_cmd_s*)(this->workspace_virt+s);
		struct changereadcolumn_cmd_s* changereadcolumn_cmd_phys = (struct changereadcolumn_cmd_s*)(this->workspace_phys+s);
		
		/* change read column command */
		gpmi_nand_changereadcolumn_cmd_prepare(changereadcolumn_cmd_virt, O);

		memset(&sgl,0,sizeof(sgl));
		sgl.dma_address = (dma_addr_t)changereadcolumn_cmd_phys->cycle1;
		sgl.length = sizeof(changereadcolumn_cmd_phys->cycle1);
		
		desc = dmaengine_prep_slave_sg(channel, &sgl, 1, DMA_TRANS_NONE, DMA_PREP_CONTINUE | DMA_FSL_CYCLE1);
		if (!desc) {
			goto exit_error_desc;
		}
		
		memset(&sgl,0,sizeof(sgl));
		sgl.dma_address = (dma_addr_t)changereadcolumn_cmd_phys->cycle2;
		sgl.length = sizeof(changereadcolumn_cmd_phys->cycle2);
		
		desc = dmaengine_prep_slave_sg(channel, &sgl, 1, DMA_TRANS_NONE, DMA_PREP_CONTINUE | DMA_FSL_CYCLE2);
		if (!desc) {
			goto exit_error_desc;
		}

		this->page_offset = O;
	}

	memset(&sgl,0,sizeof(sgl));
	sgl.dma_address = (dma_addr_t)payload;
	sgl.offset = (dma_addr_t)auxiliary;
	sgl.length = S;

	desc = dmaengine_prep_slave_sg(channel, &sgl, 1, DMA_DEV_TO_MEM, DMA_PREP_CONTINUE | DMA_FSL_BCH_ENABLE);
	if (!desc) {
		goto exit_error_desc;
	}

	desc = dmaengine_prep_slave_sg(channel, 0, 0, DMA_TRANS_NONE, DMA_PREP_INTERRUPT |
				       DMA_FSL_BCH_DISABLE);
	if (!desc) {
		goto exit_error_desc;
	}

	set_dma_type(this, DMA_FOR_READ_ECC_PAGES);
	ret = do_dma_with_bch_irq(this, desc, 1);
	if(ret)
		goto exit_error;

	this->page_offset += S;
	this->page_cached = -1;
	return ret;

exit_error_desc:
	ret = -ENOMEM;

exit_error:
	this->page_cached = -1; /* invalidate page cache */
	this->page_loaded = -1; /* invalidate page register */
	this->page_offset = -1; /* beginning of full page */
	return ret;	
}

static struct dma_async_tx_descriptor* gpmi_nand_enqueue_rw_cmd(struct gpmi_nand_data *this, int *cmd_index, int cmd0, int column, int page, int cmd1) {
	
	struct dma_chan *channel = get_dma_chan(this);
	struct dma_async_tx_descriptor *desc = 0;
	struct scatterlist sgl;

	int cmd_virt = (int)(this->workspace_virt);
	int cmd_phys = (int)(this->workspace_phys);
	struct rw_cmd_s* rw_cmd_virt = (struct rw_cmd_s*)(cmd_virt + *cmd_index);
	struct rw_cmd_s* rw_cmd_phys = (struct rw_cmd_s*)(cmd_phys + *cmd_index);

	gpmi_nand_rw_cmd_prepare(rw_cmd_virt, cmd0, column, page, cmd1);

	if(cmd0>=0) {
	
		memset(&sgl,0,sizeof(sgl));
		sgl.dma_address = (dma_addr_t)rw_cmd_phys->cycle1;
		sgl.length = sizeof(rw_cmd_phys->cycle1);
		
		desc = dmaengine_prep_slave_sg(channel, &sgl, 1, DMA_TRANS_NONE, DMA_PREP_CONTINUE | DMA_FSL_CYCLE1);
		if (!desc)
			return desc;
	}

	if(cmd1>=0) {

		memset(&sgl,0,sizeof(sgl));
		sgl.dma_address = (dma_addr_t)rw_cmd_phys->cycle2;
		sgl.length = sizeof(rw_cmd_phys->cycle2);
		
		desc = dmaengine_prep_slave_sg(channel, &sgl, 1, DMA_TRANS_NONE, DMA_PREP_CONTINUE | DMA_FSL_CYCLE2);
		if (!desc)
			return desc;
	}

	*cmd_index += sizeof(struct rw_cmd_s);

	return desc;
}

static struct dma_async_tx_descriptor* gpmi_nand_enqueue_changereadcolumn_cmd(struct gpmi_nand_data *this, int *cmd_index, int column) {
	
	struct dma_chan *channel = get_dma_chan(this);
	struct dma_async_tx_descriptor *desc;
	struct scatterlist sgl;

	int cmd_virt = (int)(this->workspace_virt);
	int cmd_phys = (int)(this->workspace_phys);
	struct changereadcolumn_cmd_s* changereadcolumn_cmd_virt = (struct changereadcolumn_cmd_s*)(cmd_virt + *cmd_index);
	struct changereadcolumn_cmd_s* changereadcolumn_cmd_phys = (struct changereadcolumn_cmd_s*)(cmd_phys + *cmd_index);

	gpmi_nand_changereadcolumn_cmd_prepare(changereadcolumn_cmd_virt, column);

	memset(&sgl,0,sizeof(sgl));
	sgl.dma_address = (dma_addr_t)changereadcolumn_cmd_phys->cycle1;
	sgl.length = sizeof(changereadcolumn_cmd_phys->cycle1);
	
	desc = dmaengine_prep_slave_sg(channel, &sgl, 1, DMA_TRANS_NONE, DMA_PREP_CONTINUE | DMA_FSL_CYCLE1);
	if (!desc)
		return desc;

	memset(&sgl,0,sizeof(sgl));
	sgl.dma_address = (dma_addr_t)changereadcolumn_cmd_phys->cycle2;
	sgl.length = sizeof(changereadcolumn_cmd_phys->cycle2);
	
	desc = dmaengine_prep_slave_sg(channel, &sgl, 1, DMA_TRANS_NONE, DMA_PREP_CONTINUE | DMA_FSL_CYCLE2);
	if (!desc)
		return desc;

	*cmd_index += sizeof(struct changereadcolumn_cmd_s);

	return desc;
}


static struct dma_async_tx_descriptor* gpmi_nand_enqueue_wait_for_ready(struct gpmi_nand_data *this) {
	struct dma_chan *channel = get_dma_chan(this);
	return dmaengine_prep_slave_sg(channel, 0, 0, DMA_TRANS_NONE, DMA_PREP_CONTINUE | DMA_FSL_WAIT_READY);
}

static struct dma_async_tx_descriptor*  gpmi_nand_enqueue_read_data(struct gpmi_nand_data *this, int addr, int len, int last) {
	struct dma_chan *channel = get_dma_chan(this);
	struct dma_async_tx_descriptor *desc;
	struct scatterlist sgl;
	int chip = this->current_chip;
	int dma_prep;

	memset(&sgl,0,sizeof(sgl));
	sgl.dma_address = addr;
	sgl.length = len;
	
	/* if we are at the last plane and if there are no lcbbms then stop dma and notify driver */
	if(last)
		dma_prep = DMA_PREP_INTERRUPT;
	else
		dma_prep = DMA_PREP_CONTINUE;
	
	desc = dmaengine_prep_slave_sg(channel, &sgl, 1, DMA_DEV_TO_MEM, dma_prep | DMA_FSL_CHIPSELECT(chip));
	if (!desc)
		return desc;

	return desc;
}

#define BBT_BLOCK_GOOD		0x00
#define BBT_BLOCK_WORN		0x01
#define BBT_BLOCK_RESERVED	0x02
#define BBT_BLOCK_FACTORY_BAD	0x03

#define BBT_ENTRY_MASK		0x03
#define BBT_ENTRY_SHIFT		2

static inline uint8_t bbt_get_entry(struct nand_chip *chip, int block)
{
	uint8_t entry = chip->bbt[block >> BBT_ENTRY_SHIFT];
	entry >>= (block & BBT_ENTRY_MASK) * 2;
	return entry & BBT_ENTRY_MASK;
}

static inline void bbt_mark_entry(struct nand_chip *chip, int block,
		uint8_t mark)
{
	uint8_t msk = (mark & BBT_ENTRY_MASK) << ((block & BBT_ENTRY_MASK) * 2);
	chip->bbt[block >> BBT_ENTRY_SHIFT] |= msk;
}

static inline void bbt_reset_entry(struct nand_chip *chip, int block)
{
	uint8_t msk = BBT_ENTRY_MASK << ((block & BBT_ENTRY_MASK) * 2);
	chip->bbt[block >> BBT_ENTRY_SHIFT] &= ~msk;
}

int gpmi_scan_bbm_multiplanecached(struct gpmi_nand_data *this) {

	struct mtd_info  *mtd = &this->mtd;
	struct nand_chip *chip = &this->nand;
 	struct bch_geometry *nfc_geo = &this->bch_geometry;
	struct dma_async_tx_descriptor *desc = 0;
	struct timespec ts0, ts1;
	int t;

	int numblocks = mtd->size >> chip->bbt_erase_shift;
	int pagesperblock = mtd->erasesize >> chip->page_shift;
	int fbbm_column = mtd->writesize;
	int lcbbm_column = nfc_geo->page_size;
	int fbbm_len = 1;
	int lcbbm_len = gpmilifecyclemarkers;

	int cachedread   = 0;
	int numpages     = 1;
	int numplanes    = gpminumplanes;
	int onfi         = 0;

	int block_requested = 0;
	int page_requested  = 0; /* page number within block */
	int block_available = 0;
	int page_available  = 0; /* page number within block */
	int page_scanoffset = 0;

	int loops;
	int cmd_index = 0;

	int ret;
	int l,i;

	PFLASHINFOEXT_SSW entry = this->custom_params;

	if(gpmicachedread && (this->nand.options & NAND_CACHEDREAD))
		cachedread = 1;

	if(chip->bbt_options & NAND_BBT_SCAN2NDPAGE)
		numpages = 2;

	if(chip->bbt_options & NAND_BBT_SCANLASTPAGE)
		page_scanoffset = pagesperblock - numpages;

	if(entry && (entry->dwFeatures & NAND_FEATURE_ONFI)) {
		onfi = 1;
		cachedread = 0; /* cachedread not working for MT29F16G08ABACA! investigation needed */
	}

	/* Ksc entry->dwNumPlanes must be consider if multiplane is activated by module param */
	/* if gpminumplanes == -1 (not initialized) numplanes must be set to one */
	if(entry && (gpminumplanes != 0))
		numplanes = entry->dwNumPlanes;
	if (gpminumplanes < 0)
		numplanes = 1;

	loops = numblocks * numpages / numplanes + cachedread;

	ktime_get_ts(&ts0);

	for(l=0;l<loops;l++) {

		if(l<loops-cachedread) {

			for(i=0;i<numplanes;i++) {
				int cmd0, cmd1;
				int page;
				int column;

				/* If cached-read is disabled or the multi-plane access is onfi
				   compliant, then the address always needs to be sent.
				   For MT29F08G08 (multi-plane access not onfi compliant) with
				   cached-read enabled, it is sufficient to send an address only
				   for the first page in a block */

				/* command 1 + address */
				if((page_requested==0) || (cachedread==0) || (onfi==1)) {
					cmd0 = NAND_CMD_READ0;
					page = (block_requested+i)*pagesperblock + page_requested + page_scanoffset;
					column = fbbm_column;
				}
				else {
					cmd0 = -1;
					page = 0;
					column = 0;
				}

				/* command 2 */
				if(i<numplanes-1)
					if(onfi==1)
						cmd1 = NAND_CMD_READMULTIPLANE;
					else
						cmd1 = -1;
				else
					if((l==0) || (cachedread==0))
						cmd1 = NAND_CMD_READSTART;
					else
						cmd1 = NAND_CMD_CACHEDREAD;

				/* issue the commands (if any) */
				if((cmd0>=0) || (cmd1>=0)) {
					desc = gpmi_nand_enqueue_rw_cmd(this, &cmd_index, cmd0, column, page, cmd1);
					if(!desc) return -EINVAL;
				}
			}

			/* advance page and block counters */
			page_requested++;
			if(page_requested==numpages) {
				page_requested = 0;
				block_requested += numplanes;
			}
		}
		else {
			desc = gpmi_nand_enqueue_rw_cmd(this, &cmd_index, -1, 0, 0, NAND_CMD_CACHEDREAD_LAST);
			if(!desc) return -EINVAL;			
		}

		/* wait for ready */
		desc = gpmi_nand_enqueue_wait_for_ready(this);
		if(!desc) return -EINVAL;

		/* start de-queuing data after requests have been issued (in uncached mode, start immediately) */
		if(l>=cachedread) {

			unsigned char* bbm_virt = (unsigned char*)this->page_buffer_virt;
			dma_addr_t bbm_phys = this->page_buffer_phys;

			/* iterrate through the planes for reading */
			for(i=0;i<numplanes;i++) {
				int last = i==numplanes-1 ? 1:0; /* dma stop marker */
				int page = (block_available+i)*pagesperblock + page_available + page_scanoffset;

				/* jump to factory bad block marker / switch to plane */
				if((i>0)||(onfi)) {
					desc = gpmi_nand_enqueue_rw_cmd(this, &cmd_index, NAND_CMD_RNDOUT0TP, fbbm_column, page, NAND_CMD_RNDOUTSTART);
					if(!desc) return -EINVAL;
				}
				else if(cachedread) {
					desc = gpmi_nand_enqueue_changereadcolumn_cmd(this, &cmd_index, fbbm_column);
					if(!desc) return -EINVAL;
				}

				if(lcbbm_len==0) {

					/* read factory bad block marker and potentially stop dma */
					desc = gpmi_nand_enqueue_read_data(this, bbm_phys, fbbm_len, last);
					if(!desc) return -EINVAL;
					bbm_phys += fbbm_len;
				}
				else {

					/* read factory bad block marker (always continue dma) */
					desc = gpmi_nand_enqueue_read_data(this, bbm_phys, fbbm_len, 0);
					if(!desc) return -EINVAL;
					bbm_phys += fbbm_len;

					/* jump to life cycle bad block marker */
					desc = gpmi_nand_enqueue_changereadcolumn_cmd(this, &cmd_index, lcbbm_column);
					if(!desc) return -EINVAL;
					
					/* read life cycle bad block marker and potentially stop dma */
					desc = gpmi_nand_enqueue_read_data(this, bbm_phys, lcbbm_len, last);
					if(!desc) return -EINVAL;
					bbm_phys += lcbbm_len;
				}
			}
			
			/* transfer the data & reset the command index */
			set_dma_type(this, DMA_FOR_READ_BBM);
			ret = do_dma_without_bch_irq(this, desc);
			if(ret) return ret;
			cmd_index = 0;

			/* iterrate through the planes to check for bad blocks */
			for(i=0;i<numplanes;i++) {
				int j;
				int setbits;

				/* check for factory bad blocks */
				setbits = 0;
				for(j=0;j<fbbm_len;j++) {
					setbits += hweight8(*bbm_virt);
					bbm_virt++;
				}
				if(setbits < (fbbm_len<<2)) {
					bbt_mark_entry(chip, block_available+i, BBT_BLOCK_FACTORY_BAD);
					bbm_virt += lcbbm_len; /* proceed with next factory bad block */
				}
				else {
					/* check for life cycle bad blocks (if any) */
					if(lcbbm_len) {
						setbits = 0;
						for(j=0;j<lcbbm_len;j++) {
							setbits += hweight8(*bbm_virt);
							bbm_virt++;
						}
						if(setbits < (lcbbm_len<<2)) {
							bbt_mark_entry(chip, block_available+i, BBT_BLOCK_WORN);
						}
					}
				}
			}

			/* advance page/block available */
			page_available++;
			if(page_available==numpages) {
				page_available = 0;
				block_available += numplanes;
			}
		}
	}

	ktime_get_ts(&ts1);

/*
        // add a couple of bad blocks for recovery testing
        // can be deleted after successfull validation
	bbt_mark_entry(chip, 0x01, BBT_BLOCK_FACTORY_BAD);
	bbt_mark_entry(chip, 0x02, BBT_BLOCK_FACTORY_BAD);
	bbt_mark_entry(chip, 0x11, BBT_BLOCK_WORN);
	bbt_mark_entry(chip, 0x12, BBT_BLOCK_WORN);
*/

	/* re-check if blocks are realy bad */
	for(i=0;i<numblocks;i++) {
		int j;
		int p;
		int setbits;
		unsigned char fbbm[fbbm_len];
		unsigned char lcbbm[lcbbm_len];
		unsigned int page = i * pagesperblock + page_scanoffset;
		uint8_t bb = bbt_get_entry(chip, i);

		switch(bb) {
		case  BBT_BLOCK_FACTORY_BAD:
		case BBT_BLOCK_WORN:
			
			bbt_reset_entry(chip, i);
			for(p=0;p<numpages;p++) {

				/* re-read fbbm and lcbbm */
				chip->cmdfunc(mtd, NAND_CMD_READ0, fbbm_column, page);
				chip->read_buf(mtd, fbbm, fbbm_len);
				chip->cmdfunc(mtd, NAND_CMD_RNDOUT, lcbbm_column, -1);
				chip->read_buf(mtd, lcbbm, lcbbm_len);
				
				/* check for factory bad blocks */
				setbits = 0;
				for(j=0;j<fbbm_len;j++) {
					setbits += hweight8(fbbm[j]);
				}
				if(setbits < (fbbm_len<<2)) {
					bbt_mark_entry(chip, i, BBT_BLOCK_FACTORY_BAD);
				}
				else {
					/* check for life cycle bad blocks (if any) */
					if(lcbbm_len) {
						setbits = 0;
						for(j=0;j<lcbbm_len;j++) {
							setbits += hweight8(lcbbm[j]);
						}
						if(setbits < (lcbbm_len<<2)) {
							bbt_mark_entry(chip, i, BBT_BLOCK_WORN);
						}
					}
				}
				page++;
			}
		}

		if(bbt_get_entry(chip, i) == BBT_BLOCK_GOOD) {
			switch(bb) {
			case BBT_BLOCK_FACTORY_BAD:
				pr_warn("Recovered bad eraseblock at %d at 0x%012llx (factory bad)\n",i,(long long unsigned int)i*mtd->erasesize);
				break;
			case BBT_BLOCK_WORN:
				pr_warn("Recovered bad eraseblock at %d at 0x%012llx (life-cycle bad)\n",i,(long long unsigned int)i*mtd->erasesize);
				break;
			}
		}
	}

	for(i=0;i<numblocks;i++) {
		switch(bbt_get_entry(chip, i)) {
		case  BBT_BLOCK_FACTORY_BAD:
			pr_warn("Bad eraseblock at %d at 0x%012llx (factory bad)\n",i,(long long unsigned int)i*mtd->erasesize);
			break;
		case BBT_BLOCK_WORN:
			pr_warn("Bad eraseblock at %d at 0x%012llx (life-cycle bad)\n",i,(long long unsigned int)i*mtd->erasesize);
			break;
		default:
			break;
		}
	}

	t = (ts1.tv_sec-ts0.tv_sec)*1000000 + (ts1.tv_nsec-ts0.tv_nsec)/1000;
	printk(KERN_INFO "bbm scanning time: %i us (multiplanecached)\n",t);

	/* legacy bbt handling */
	if(gpmiignorelegacybbt) {

		loff_t offs;
		size_t retlen;
		int ret_bbt;
		int ret_mirror;
		int block_bbt;
		
		uint8_t bbt_pattern[] = {'B', 'b', 't', '0' };
		uint8_t mirror_pattern[] = {'1', 't', 'b', 'B' };
		size_t len = 4;
		uint8_t buf[len];
		
		offs = mtd->size - NAND_BBT_SCAN_MAXBLOCKS * mtd->erasesize;

		for(i=0;i<NAND_BBT_SCAN_MAXBLOCKS;i++) {
			
			block_bbt = offs >> chip->bbt_erase_shift;
			if(gpmiignorelegacybbtassumegood || (bbt_get_entry(chip, block_bbt) == BBT_BLOCK_GOOD)) { 

				/* read the bbt marker */
				ret = mtd_read(mtd, offs, len, &retlen, buf);
				if(ret || (retlen!=len)) {
					printk(KERN_ERR "reading bbt block failed (ret=%i retlen=%i)",ret,retlen);
					break;
				}
				offs += mtd->erasesize;
				
				/* compare if bbt pattern or bbt mirror pattern is present */
				ret_bbt = memcmp(buf, bbt_pattern, len);
				ret_mirror = memcmp(buf, mirror_pattern, len);

				if((ret_bbt==0) || (ret_mirror==0)) {
					int j;
					
					offs = mtd->size - NAND_BBT_SCAN_MAXBLOCKS * mtd->erasesize;
					
					for(j=0;j<NAND_BBT_SCAN_MAXBLOCKS;j++) {

						/* reserve block in ram */
						block_bbt = offs >> chip->bbt_erase_shift;
						bbt_mark_entry(chip, block_bbt, BBT_BLOCK_RESERVED);

						/* mark block life-cycle bad for the next boot */
						// chip->block_markbad(mtd, offs);
						offs += mtd->erasesize;

						printk(KERN_WARNING "bbt found, reserved block %i\n", block_bbt);
					}
					break;
				}
			}
		}
	}
	else if (gpmiassumelegacybbt) {
		loff_t offs;
		int block_bbt;
		offs = mtd->size - NAND_BBT_SCAN_MAXBLOCKS * mtd->erasesize;
		for(i=0;i<NAND_BBT_SCAN_MAXBLOCKS;i++) {	
			block_bbt = offs >> chip->bbt_erase_shift;
			bbt_mark_entry(chip, block_bbt, BBT_BLOCK_RESERVED);
			offs += mtd->erasesize;
			printk(KERN_WARNING "bbt assumed, reserved block %i\n", block_bbt);
		}
	}

	return 0;
}
EXPORT_SYMBOL(gpmi_scan_bbm_multiplanecached);

extern dma_addr_t mxs_dma_ccw_pyhs;

void gpmi_restart_dma(struct gpmi_nand_data *this)
{
	struct resources *r = &this->resources;
	void __iomem *apbh = ioremap (0x00110000, 0x1000);
	void __iomem *gpmi = r->gpmi_regs;
	void __iomem *bch  = r->bch_regs;


	/* save register settings */

	int apbh_ctrl0 = readl(apbh);

	int gpmi_ctrl0   = readl(gpmi + HW_GPMI_CTRL0);
	int gpmi_ctrl1   = readl(gpmi + HW_GPMI_CTRL1);
	int gpmi_timing0 = readl(gpmi + HW_GPMI_TIMING0);
	int gpmi_timing1 = readl(gpmi + HW_GPMI_TIMING1);
	int gpmi_timing2 = readl(gpmi + HW_GPMI_TIMING2);
	int gpmi_dll_enable = gpmi_ctrl1 & (1<<17);

	int bch_ctrl          = readl(bch + HW_BCH_CTRL);
	int bch_mode          = readl(bch + HW_BCH_MODE);
	int bch_layout_select = readl(bch + HW_BCH_LAYOUTSELECT);
	int bch_flash0layout0 = readl(bch + HW_BCH_FLASH0LAYOUT0);
	int bch_flash0layout1 = readl(bch + HW_BCH_FLASH0LAYOUT1);

	
	/* reset the hardware blocks */
	gpmi_reset_block(apbh, false);
	gpmi_reset_block(gpmi, false);
	gpmi_reset_block(bch,  false);
	

	/* restore bch register settings */
	writel(bch_ctrl         , bch  + HW_BCH_CTRL);
	writel(bch_mode         , bch  + HW_BCH_MODE);
	writel(bch_layout_select, bch  + HW_BCH_LAYOUTSELECT);
	writel(bch_flash0layout0, bch  + HW_BCH_FLASH0LAYOUT0);
	writel(bch_flash0layout1, bch  + HW_BCH_FLASH0LAYOUT1);

	/* restore gpmi register settings */
	writel(gpmi_timing0, gpmi + HW_GPMI_TIMING0);
	writel(gpmi_timing1, gpmi + HW_GPMI_TIMING1);
	writel(gpmi_timing2, gpmi + HW_GPMI_TIMING2);
	writel(gpmi_ctrl0  , gpmi + HW_GPMI_CTRL0);
	writel(gpmi_ctrl1 & (~(1<<17)), gpmi + HW_GPMI_CTRL1);
	if(gpmi_dll_enable) {
		writel(gpmi_dll_enable, gpmi + HW_GPMI_CTRL1_SET);

		/* wait at least 64 gpmi clock cycles after enabling dll */
		msleep(1);
	}

	/* re-kick the dma chain */
	writel(apbh_ctrl0      , apbh + 0x000);
	writel(mxs_dma_ccw_pyhs, apbh + 0x110);
	writel(1               , apbh + 0x140);
	
	iounmap(apbh);

}
