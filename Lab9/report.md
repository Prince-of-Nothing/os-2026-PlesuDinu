# Lab 9 – Watching System Calls with strace

Environment: my own Linux laptop, `strace` installed, gcc with `-Wall -Wextra` (`syscalls.c` compiles with no warnings). Output below is real; `note.txt` is created by the program in the current folder.

## Part 1 – See the calls of a real command

```
$ strace -f -e trace=openat,read,write,close ls -l
... (the first lines, where the dynamic loader opens libc, the locale files and the user database, are not shown)
close(3)                                = 0
write(1, "total 4\n", 8total 4
)               = 8
openat(AT_FDCWD, "/etc/localtime", O_RDONLY|O_CLOEXEC) = 3
read(3, "TZif2\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\20\0\0\0\20\0\0\0\0"..., 4096) = 2424
read(3, "TZif2\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\20\0\0\0\20\0\0\0\0"..., 4096) = 1509
close(3)                                = 0
write(1, "-rw-r--r-- 1 user user    0 Nov "..., 50-rw-r--r-- 1 user user    0 Nov 30 01:53 note.txt
) = 50
write(1, "-rw-r--r-- 1 user user 1054 Nov "..., 52-rw-r--r-- 1 user user 1054 Nov 30 01:53 syscalls.c
) = 52
close(1)                                = 0
close(2)                                = 0
+++ exited with 0 +++
```

How many calls does a simple `ls` make? `strace -c ls` reports **136** system calls in total; `ls -l` makes **315** (the second figure of this part). The extra ones are not about files: to print the owner and group *names* instead of numbers, `ls -l` talks to the user database (it opens `AF_UNIX` sockets and connects to `/run/systemd/userdb/...`; I saw the `socket` and `connect` calls, and also `epoll`, `sendto`).

**Observe.** `ls` prints with the **`write`** system call, to descriptor **1** (stdout, the terminal). On a terminal the C library flushes stdout at every newline (line buffering), so `ls -l` writes its listing line by line: `write(1, "total 4\n", 8)`, then one `write` per file (50 and 52 bytes above). When the output is not a terminal (here `> /dev/null`, the second figure) stdout is fully buffered and the whole listing leaves in one call.

## Part 2 – A program that calls the kernel directly

```
$ gcc -Wall -Wextra -o syscalls syscalls.c ; ./syscalls
open returned descriptor 3
write sent 14 bytes
read got 14 bytes: hello, kernel

$ strace -e trace=openat,write,read,close ./syscalls          # output on the terminal
openat(AT_FDCWD, "/etc/ld.so.cache", O_RDONLY|O_CLOEXEC) = 3
close(3)                                = 0
openat(AT_FDCWD, "/usr/lib/libc.so.6", O_RDONLY|O_CLOEXEC) = 3
read(3, "\177ELF\2\1\1\3\0\0\0\0\0\0\0\0\3\0>\0\1\0\0\0P\177\2\0\0\0\0\0"..., 1024) = 1024
close(3)                                = 0
openat(AT_FDCWD, "note.txt", O_WRONLY|O_CREAT|O_TRUNC, 0644) = 3
write(1, "open returned descriptor 3\n", 27open returned descriptor 3
) = 27
write(3, "hello, kernel\n", 14)         = 14
write(1, "write sent 14 bytes\n", 20write sent 14 bytes
)   = 20
close(3)                                = 0
openat(AT_FDCWD, "note.txt", O_RDONLY)  = 3
read(3, "hello, kernel\n", 63)          = 14
write(1, "read got 14 bytes: hello, kernel"..., 33read got 14 bytes: hello, kernel
) = 33
close(3)                                = 0
+++ exited with 0 +++

$ strace -e trace=openat,write,read,close ./syscalls > /dev/null   # output redirected (the end)
openat(AT_FDCWD, "note.txt", O_RDONLY)  = 3
read(3, "hello, kernel\n", 63)          = 14
close(3)                                = 0
write(1, "open returned descriptor 3\nwrite"..., 80) = 80
+++ exited with 0 +++
```

My C `open` became `openat(AT_FDCWD, ...)` (the modern form of the system call, relative to the current directory). On the terminal each `printf` line is written at once (line buffering): the `write(1, ...)` calls of 27, 20 and 33 bytes are mixed with the file calls, in the order of the program. With the output redirected (`> /dev/null`, last figure of this part) the three lines are collected in the buffer and leave in one `write(1, ..., 80)` at the end, after the file work.

**Observe.** Descriptors 0, 1 and 2 are already taken by the three standard streams every process starts with: 0 = stdin (keyboard), 1 = stdout (screen), 2 = stderr (screen, for errors). `open` returns the smallest free number, and that is 3.

## Part 3 – Count one kind of call

```
$ strace -c cat syscalls.c > /dev/null
% time     seconds  usecs/call     calls    errors syscall
------ ----------- ----------- --------- --------- ----------------
 28.62    0.000085           3        23           mmap
 26.94    0.000080           2        31        12 openat
 11.45    0.000034           1        21           close
 10.44    0.000031           1        20           fstat
  6.73    0.000020           6         3           mprotect
  3.37    0.000010           2         5           read
  3.37    0.000010           3         3           brk
  3.03    0.000009           9         1           munmap
  1.68    0.000005           2         2           getrandom
  0.67    0.000002           2         1           arch_prctl
  0.67    0.000002           2         1           futex
  0.67    0.000002           2         1           set_tid_address
  0.67    0.000002           2         1           fadvise64
  0.67    0.000002           2         1           prlimit64
  0.34    0.000001           1         1           write
  0.34    0.000001           1         1           set_robust_list
  0.34    0.000001           1         1           rseq
  0.00    0.000000           0         1         1 access
  0.00    0.000000           0         1           execve
  0.00    0.000000           0         2           newfstatat
------ ----------- ----------- --------- --------- ----------------
100.00    0.000297           2       121        13 total
```

To see what the five reads are, I listed them with `strace -e trace=read,openat` (re-run on Dec 7 with a locale setting that makes the C library read its locale alias file, as my terminal did; the many `openat` calls above, 12 of them failing, are the C library looking for locale files):

```
read(3, "\177ELF\2\1\1\3\0\0\0\0\0\0\0\0\3\0>\0\1\0\0\0P\177\2\0\0\0\0\0"..., 1024) = 1024
openat(AT_FDCWD, "/usr/share/locale/locale.alias", O_RDONLY|O_CLOEXEC) = 3
read(3, "# Locale name alias data base.\n#"..., 4096) = 2998
read(3, "", 4096)                       = 0
openat(AT_FDCWD, "syscalls.c", O_RDONLY) = 3
read(3, "/* syscalls.c - open, write, rea"..., 262144) = 1054
read(3, "", 262144)                     = 0
```

**Observe.** `cat` made **5** `read` calls (Figure 3.1). One is the loader reading the ELF header of `libc.so.6` (1024 bytes), two read the locale alias file (its 2998 bytes, then 0), and two are for the file itself: `read(3, "/* syscalls.c ...", 262144) = 1054` returns the 1054 bytes of the file, and a second `read(3, "", 262144) = 0` returns 0 to say "end of file". Reading a file needs more than one `read` because `read` returns only what is available and cannot tell the program that the file has ended: the program has to call it again until it returns 0.
