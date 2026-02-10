##############################################################################
#
#       Copyright (c) 2015 The Linux Foundation.All rights reserved.
#
#
#       Redistribution and use in source and binary forms, with or without
# modification, are permitted (subject to the limitations in the disclaimer
# below) provided that the following conditions are met:
#
#    * Redistributions of source code must retain the above copyright notice,
#      this list of conditions and the following disclaimer.
#    * Redistributions in binary form must reproduce the above copyright
#      notice, this list of conditions and the following disclaimer in the
#      documentation and/or other materials provided with the distribution.

#       NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY
# THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
# CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING,
# BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
# FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
# HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
# SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
# PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
# OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
# WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
# OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
# ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
##############################################################################

set (_csr_classes_list)
if (CSR_JAVA_OUTPUT_FILE AND CSR_JAVA_ARCHIVE_LOCATIONS)
    file (WRITE ${CSR_JAVA_OUTPUT_FILE} "")
    string(REPLACE ":" ";" _match ${CSR_JAVA_ARCHIVE_LOCATIONS})
    foreach (_csr_java_archive_location ${_match})
        file (GLOB_RECURSE _csr_java_classes "${_csr_java_archive_location}/*.class")
        foreach(_csr_java_class ${_csr_java_classes})
            file(RELATIVE_PATH _csr_java_class ${_csr_java_archive_location} ${_csr_java_class})
            list (FIND _csr_classes_list ${_csr_java_class} _index)
            if (_index EQUAL -1)
                list (APPEND _csr_classes_list ${_csr_java_class})
                file(APPEND ${CSR_JAVA_OUTPUT_FILE} "-C ${_csr_java_archive_location} ${_csr_java_class}\n")
            endif()
        endforeach()
    endforeach()
endif()
