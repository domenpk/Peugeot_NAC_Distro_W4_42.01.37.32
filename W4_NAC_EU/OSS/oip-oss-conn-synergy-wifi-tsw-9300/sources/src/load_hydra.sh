#! /bin/sh
reset_gpio=$1

if ! [ $(lsmod | grep btrecovery &> /dev/null) ]; then
  insmod /lib/modules/KERNEL_VERSION/kernel/drivers/btrecovery/btrecovery.ko gpio=$reset_gpio
fi

if [ "$2" = "disable_power_control" ]; then
	if [ "$3" = "low_sdio_frequency" ]; then
		arg1="SDIOFrequency=50000000"
		arg2="DisableDeepsleep=1"
	else
		arg1=""
		arg2="DisableDeepsleep=1"
	fi
else
	if [ "$2" = "low_sdio_frequency" ]; then
		arg1="SDIOFrequency=50000000"
		arg2=""
	else
		arg1=""
		arg2=""
	fi
fi
insmod /lib/modules/KERNEL_VERSION/extra/oska.ko
insmod /lib/modules/KERNEL_VERSION/extra/csr_sdio_mmc.ko
insmod /lib/modules/KERNEL_VERSION/extra/hydra_core.ko $arg1 $arg2
insmod /lib/modules/KERNEL_VERSION/extra/hydra_sdio.ko
