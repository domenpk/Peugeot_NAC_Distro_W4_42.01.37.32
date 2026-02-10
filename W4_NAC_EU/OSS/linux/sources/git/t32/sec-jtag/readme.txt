; --------------------------------------------------------------------------------
; @Title: IMX6 Secure JTAG Files - README
; @Description: -
; @Author: KJM
; @Chip: IMX6*
; @Copyright: (C) 1989-2014 Lauterbach GmbH, licensed for use with TRACE32(R) only
; --------------------------------------------------------------------------------
; $Id: readme.txt 7026 2014-04-28 16:42:44Z kjmal $

The scripts enable the secure jtag (sjc) using the challenge/response mechanism.

1. Enter the response in calculate_response.cmm. The script gets the challenge as parameter (&challenge)
2. Call attachimx.cmm