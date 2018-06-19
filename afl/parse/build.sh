#!/bin/bash

cd /home/benegegalaxy/afl/parse/theora
make clean
./autogen.sh
./configure

for f in $(find . -type f)
do
	sed -i 's/\(^.*define[^d].*OC_X86_64.*\)/\/\/ \1 \/\/ MODIFIED FOR FUZZING/' $f
done

mv configure configure.old
mv autogen.sh autogen.sh.old
echo '#!/bin/bash' > configure
echo '#!/bin/bash' > autogen.sh
if make
then
	if make install
	then
		make check
	fi
fi
mv configure.old configure
mv autogen.sh.old autogen.sh
