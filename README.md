# theora-fuzz
Everything you need to get started fuzzing Ogg Theora in a VM using AFL.

## Usage
To start fuzzing the dump\_video example theora decoder program on a new cloud VM:
1. Obtain the cloud VM, with as large a CPU/RAM ratio as possible.
2. `git clone` this directory
3. `cd` into the `afl` subdirectory
4. `sudo apt-get install libogg0 libogg-dev libogg-dbg autoconf afl libtool less`
5. obtain and install https://github.com/BenEgeIzmirli/just_use_afl-gcc_already
6. `./autogen.sh && make && make install && make check`
7. This part is kind of tricky. They decided that all of their example apps need
   some horrible form of automated system that generates a bash script that sets
   the environment variables then forks into the real executable. Of course,
   fuzzing a bash script that forks into our executable is horrendously
   inefficient. So, we need to figure out what environment changes it does before
   forking.
   1. Open up `./parse/theora/examples/dump_video` for editing
   2. Find the `func_exec_program_core` function
   3. Right before the `exec` command, insert the following bash command:
      ```
      env | sed "s/\(.*\)/export \1/" | sed "s/=\(.*\)/='\1'/" > /tmp/env
      ```
      This command takes the environment that will successfully run the "real"
      dump\_video binary (found in `./parse/theora/examples/.libs/dump_video`),
      and turns it into an executable bash script that will set all of the
      necessary environment variables.
   4. Execute a dry run of the dump\_video bash script, giving it a valid TIR
      file. (This version of the dump\_video source is modified to take TIR
      files, parse them back into OGV, and parse those into a raw video
      stream.)
   5. Execute the following command:
      ```
      source /tmp/env
      ```
      This will run the contents of the file we generated in step 7.3, not in
      a subshell (as would be the case if you ran `bash /tmp/env`), but
      directly in this shell's environment context itself. The `export`
      statements added in 7.3 ensure that the variables are not set locally
      for this bash environment (as would be the case with just running
      `somevar=asdf`), but rather set for this shell and all subprocesses.
   6. Confirm that the compiled C executable now works, by running the "real"
      executable `./parse/theora/examples/.libs/dump_video` with a TIR file as
      input.
8. Open a new `screen` instance. Within the instance, run the following command:
   ```
      afl-fuzz -i testcase_dir -o sync_dir -M fuzzer01 -m 100MB \
         ./parse/theora/examples/.libs/dump_video @@
   ```
   This will start the AFL master thread, as indicated by the `-M` flag. If you want
   to fuzz on different files, modify the files found in testcase\_dir as needed.
9. Use ctrl-A ctrl-D to detach from the screen instance. Start a new screen. In
   this instance, run the following command:
   ```
      for n in {2..N}; do afl-fuzz -i testcase_dir -o sync_dir -M fuzzer0$n \
         -m 100MB ./parse/theora/examples/.libs/dump_video @@ & :; done
   ```
   Replace N with the number of CPUs you have. This will start N-1 AFL slave
   threads that will synchronize their findings with each other using sync\_dir.
   Use ctrl-A ctrl-D to detach from the screen instance.
10. Wait for a hot sec, then use `afl-whatsup sync_dir` to check up on the fuzzing
    progress. You can use the `screen -r` command to watch the AFL status screen.

### Compiling with ASan

To compile with ASan, we need to compile in 32 bit mode. Using just\_use\_afl-gcc\_already,
insert the -m32 flag into the /usr/bin/gcc shell script. Then, because of the insane
chain of meta-languages that compile into other meta-languages that compile into other
meta-languages that compile into other meta-languages that compile into Makefiles that
recursively call each other with references to mysterious environment variables, we need
to go modify the source code where appropriate to ensure that the resultant executable does
not have any x86-64 specific dependencies.

For me, this consisted of doing a `sed -i 's/defined(OC_X86_64_ASM)/0/'` in the lib/x86
directory, because that particular preprocessor define is set even if you tell gcc to
use -m32 exclusively. For you, it might be different. This is the magic of automated
build pipelines.

You may also need to turn off leak checking. ASan outputs leaked memory detection as
an error, which leads to AFL interpreting it as a crash. In this particular executable,
leaked memory is not a concern. To do so, run the following in your shell:
```
export ASAN_OPTIONS=detect_leaks=0:abort_on_error=1:symbolize=0
```

### Rebuilding the application

Here's some busywork that can be automated using a little bash magic. First, `cd` to
the directory where your code that you want to rebuild is contained. (In this repo,
that is in parse/theora.) Then, run the following command:
```
alias remake="( cd $(pwd) ; find . -type f -name \"*.gcno\" | xargs rm ; find . -type f -name \"*.gcda\" | xargs rm ; make clean ; ./autogen.sh && make && make install && make check )"
```
From now on, if you modify the theora source files at all, just run the command `remake`
to clean the directory and rebuild all the sources in it.



