
#ifndef IMXESAISDMAMUX_H
#define IMXESAISDMAMUX_H

#include <linux/dmaengine.h>

struct esai_cfg_s {
	int base;    /* dma start address */
	int size;    /* buffersize in bytes */
	int pos;     /* current position */
	int fpp;     /* frames per period */
	int fcnt;    /* frame counter (counting downward, reload at zero) */
	int in;      /* frames filled */
	int out;     /* frames drained */
	int res0;
};

extern struct esai_cfg_s *sdma_esai_tx_init(struct dma_chan *chan,
					    void (*callback)(void*), void* data);
extern struct esai_cfg_s *sdma_esai_rx_init(struct dma_chan *chan,
					    void (*callback)(void*), void* data);
extern void sdma_esai_tx_start(struct dma_chan *chan, int slots, unsigned int use);
extern void sdma_esai_rx_start(struct dma_chan *chan, int slots, unsigned int use);
extern int sdma_esai_update_tx_config(struct dma_chan *chan, int interface);
extern int sdma_esai_update_rx_config(struct dma_chan *chan, int interface);
extern int sdma_esai_update_use(struct dma_chan *chan, unsigned int use);

#endif
