#############################################################################
#
# Copyright (c) 2013-2015 Qualcomm Technologies International, Ltd.
#
# All Rights Reserved.
#
#############################################################################
export HYDRADIR="$(pwd)/../.."
export SDIOEMBDIR=$HYDRADIR/../../../common/sdioemb/main
export OSKADIR=$HYDRADIR/../../../common/oska/main
echo $HYDRADIR
echo $SDIOEMBDIR
echo $OSKADIR
#export SDIOEMBDIR=/data/jenkins/jobs/hydra_drivers_x64_linux_daily/workspace/depot/common/sdioemb/main
#export OSKADIR=/data/jenkins/jobs/hydra_drivers_x64_linux_daily/workspace/depot/common/oska/main
#export HYDRADIR=/data/jenkins/jobs/hydra_drivers_x64_linux_daily/workspace/depot/hydra/main/drivers
cd $OSKADIR
rm -rf linux/_builds
linux/build debug
cd $SDIOEMBDIR
rm -rf linux/_builds
linux/build debug
cd $HYDRADIR
rm -rf linux/_builds
linux/build debug
