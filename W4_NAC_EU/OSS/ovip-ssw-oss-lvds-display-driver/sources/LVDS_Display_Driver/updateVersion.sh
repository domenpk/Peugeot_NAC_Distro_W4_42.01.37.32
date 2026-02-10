#!/bin/sh

# LVDS Driver Wave1_5 : Update Version script
# 
# Copyright (c) Continental AG and subsidiaries 2013,2014
#
# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation; version 2 of the License.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program; if not, write to the Free Software
# Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

FILENAME="LVDS/inc/lvds_version.h"
VERSMINORLINE="DRIVER_VER_MINOR_VER"
VERSMAJORLINE="DRIVER_VER_MAJOR_VER"
NEWFILE="LVDS/inc/new_version.h"
MAXMINORVER=256

COMPLETEMINLINE=$(grep -n $VERSMINORLINE $FILENAME)
VERSLINENO="$( cut -d ':' -f1 <<< "$COMPLETEMINLINE" )";
MINORVERSION="$(echo $COMPLETEMINLINE | rev | cut -d ' ' -f1 | rev)";
COMPLETEMINLINE=${COMPLETEMINLINE#*:}
NEWVERSION="$((MINORVERSION+1))"


function incrementMinor()
{
NEWLINE=$(echo $COMPLETEMINLINE | sed -e 's/'$MINORVERSION'/'$NEWVERSION'/g')
sed  "`echo $VERSLINENO`s/.*/`echo $NEWLINE`/g" $FILENAME > $NEWFILE

mv $NEWFILE $FILENAME
}

function incrementMajor()
{
COMPLETEMAJORLINE=$(grep -n $VERSMAJORLINE $FILENAME)
VERSLINENO="$( cut -d ':' -f1 <<< "$COMPLETEMAJORLINE" )";
MAJORVERSION="$(echo $COMPLETEMAJORLINE | rev | cut -d ' ' -f1 | rev)";
COMPLETEMAJORLINE=${COMPLETEMAJORLINE#*:}
NEWVERSION="$((MAJORVERSION+1))"
NEWLINE=$(echo $COMPLETEMAJORLINE | sed -e 's/'$MAJORVERSION'/'$NEWVERSION'/g')
sed  "`echo $VERSLINENO`s/.*/`echo $NEWLINE`/g" $FILENAME > $NEWFILE

mv $NEWFILE $FILENAME
}


if [ $NEWVERSION -eq $MAXMINORVER ]
then
NEWVERSION="$(echo 1)"
incrementMinor
incrementMajor
else
incrementMinor
fi

