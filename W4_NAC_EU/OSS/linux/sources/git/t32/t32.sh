#!/bin/sh
#
# Start lauterbach
# It assumes  the kernel is build in $0/..

set -vx

SCRIPTS=`dirname \`readlink -f $0\``
SCRIPTS=`readlink -f $SCRIPTS`

test -f $SCRIPTS/../vmlinux && KERNEL_DIR=`readlink -f $SCRIPTS/..`
export KERNEL=$KERNEL_DIR/vmlinux

export T32SYS=/opt/t32
export T32TMP=/tmp
export T32ID=T32
export T32_LX=`dirname $0`
if [ $# -eq 0 ] ; then
	# default use an init that stops a running kernel
	set -- -s ~/git/linux/t32/init.cmm
fi

$T32SYS/bin/t32marm -c $T32SYS/bin/config.t32 "$@"

