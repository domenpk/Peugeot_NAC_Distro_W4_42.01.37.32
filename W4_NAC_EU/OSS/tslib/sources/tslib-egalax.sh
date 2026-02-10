#!/bin/sh
# Copyright (c) Continental AG and subsidiaries 2017

for e in `cat /etc/default/tslib-egalax | sed '/^#/d' | sed '/^$/d'` ; do
    export $e
done
