#!/bin/bash

if [ "$#" -ne "1" ]
then
    echo "Need a file to convert to and fro"
    exit
fi

make
./ogv_to_tir $1 > /tmp/asdf
./tir_to_ogv /tmp/out.tir > /tmp/qwer
cp /tmp/out.ogv /var/www/html/files/
