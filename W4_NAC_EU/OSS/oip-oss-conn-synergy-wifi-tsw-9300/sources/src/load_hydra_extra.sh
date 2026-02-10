#! /bin/sh
##This script is a workaround for SGM kernel patch
baud=$1
port=$2
if [ "$3" = "disable_power_control" ]; then
	if [ "$4" = "low_sdio_frequency" ]; then
		#This parameter will remain though it does not mean a lot anymore since SGM(a separate branch) uses FM, and nearly all WAVEx variants mandate 50MHz for DAB EMC qualification.
		arg1="sdio_clock=50000"
		arg2="disable_power_control=1"
	else
		arg1=""
		arg2="disable_power_control=1"
	fi
else
	if [ "$3" = "low_sdio_frequency" ]; then
		arg1="sdio_clock=50000"
		arg2=""
	else
		arg1=""
		arg2=""
	fi
fi
#sleep 2
#rmmod hydra_skeleton
insmod /lib/modules/KERNEL_VERSION/extra/uart.ko
insmod /lib/modules/KERNEL_VERSION/extra/hydra_proxy.ko
ldattach -8e1s $baud 19 $port
insmod /lib/modules/KERNEL_VERSION/extra/unifi_sdio.ko $arg1 $arg2
