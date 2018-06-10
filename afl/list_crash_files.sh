#!/bin/bash

dump_video=/home/matic/fuzz/firefox/ogv/afl/parse/theora/examples/.libs/dump_video

gcc /home/matic/fuzz/firefox/ogv/afl/my_src/fix_checksums.c -o /tmp/fix_checksums

here=/home/matic/fuzz/firefox/ogv/afl

rm $here/good_crashes/inputs/*

for d in $(ls $here/sync_dir | grep fuzzer)
do
    for f in $(ls $here/sync_dir/$d/crashes | grep -v README)
    do
        full_fname=$here/sync_dir/$d/crashes/$f
        $dump_video "$full_fname" > "$here/good_crashes/outputs/$f"
        cp "$full_fname" "$here/good_crashes/inputs/$f"
        echo "$full_fname"
        /tmp/fix_checksums "$here/good_crashes/inputs/$f"
        base64 "$here/good_crashes/inputs/$f" > "$here/good_crashes/b64/$f"
    done
done

echo "<!DOCTYPE html> 
<html> 
<body> 

<br><br>
<div id='out' ></div>
<br><br>

<script>" > $here/good_crashes/rek.html

for f in $(ls $here/good_crashes/b64)
do
    md5=$(md5sum -b "$here/good_crashes/inputs/$f" | awk '{print $1}' | sed 's/^[0-9]*//')
    echo "var $md5 = \"\" +" >> $here/good_crashes/rek.html
    sed 's/\(.*\)/"\1"+/' $here/good_crashes/b64/$f >> $here/good_crashes/rek.html
    echo '"";' >> $here/good_crashes/rek.html
    echo 'vid = document.createElement("video");' >> $here/good_crashes/rek.html
    echo "vid.setAttribute(\"src\",\"data:video/theora;base64,\"+$md5);" >> $here/good_crashes/rek.html
    echo 'document.getElementById("out").appendChild(vid);' >> $here/good_crashes/rek.html
    echo "" >> $here/good_crashes/rek.html
done

echo "</script>

</body> 
</html>" >> $here/good_crashes/rek.html

cp $here/good_crashes/rek.html /var/www/html/files
