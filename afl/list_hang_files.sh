#!/bin/bash

here=/home/benegegalaxy/afl

rm $here/good_hangs/inputs/*

for d in $(ls $here/sync_dir | grep fuzzer)
do
    for f in $(ls $here/sync_dir/$d/hangs | grep -v README)
    do
        full_fname=$here/sync_dir/$d/hangs/$f
        #$here/parse/theora/examples/.libs/dump_video "$full_fname" > "$here/good_hangs/outputs/$f"
        cp "$full_fname" "$here/good_hangs/inputs/$f"
        echo "$full_fname"
        $here/tools/tir_to_ogv "$here/good_hangs/inputs/$f" > /dev/null
	mv /tmp/out.ogv "$here/good_hangs/inputs/$f"
        base64 "$here/good_hangs/inputs/$f" > "$here/good_hangs/b64/$f"
    done
done

echo "<!DOCTYPE html> 
<html> 
<body> 

<br><br>
<div id='out' ></div>
<br><br>

<script>" > $here/good_hangs/rek.html

for f in $(ls $here/good_hangs/b64)
do
    md5=$(md5sum -b "$here/good_hangs/inputs/$f" | awk '{print $1}' | sed 's/^[0-9]*//')
    echo "var $md5 = \"\" +" >> $here/good_hangs/rek.html
    sed 's/\(.*\)/"\1"+/' $here/good_hangs/b64/$f >> $here/good_hangs/rek.html
    echo '"";' >> $here/good_hangs/rek.html
    echo 'vid = document.createElement("video");' >> $here/good_hangs/rek.html
    echo "vid.setAttribute(\"src\",\"data:video/theora;base64,\"+$md5);" >> $here/good_hangs/rek.html
    echo 'document.getElementById("out").appendChild(vid);' >> $here/good_hangs/rek.html
    echo "" >> $here/good_hangs/rek.html
done

echo "</script>

</body> 
</html>" >> $here/good_hangs/rek.html

cp $here/good_hangs/rek.html /var/www/html/files
