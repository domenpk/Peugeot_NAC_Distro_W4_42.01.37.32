# Copyright (c) 2015 Mentor Graphics, Inc.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)
# Description : Added amend.inc to include new fix.

PR .= ".1"

SRC_URI += "file://001-Prevent-potential-divide-by-zero.patch \
            file://002-fix-buffer-overflow-vulnerabilities.patch \
           "

