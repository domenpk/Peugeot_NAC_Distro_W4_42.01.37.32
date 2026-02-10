#!/bin/sh

killall -s 15 ldattach

rmmod hydra_proxy
rmmod uart
rmmod unifi_sdio
rmmod hydra_sdio
usleep 500000
rmmod csr_sdio_mmc
rmmod hydra_core
usleep 500000
rmmod oska
usleep 500000
rmmod btrecovery.ko

rm /tmp/DEAD.chip
