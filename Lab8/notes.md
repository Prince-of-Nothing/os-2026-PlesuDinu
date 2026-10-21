# Lab 8 – The Same Calls Inside Your Own OS (xv6): notes

Environment: fresh upstream xv6-riscv + my programs, run in QEMU (real output). Files: `run.c`, `pingpong.c`, `primes.c` (optional), the Makefile with the UPROGS lines, and two small variants of `run.c` used for steps 1.3 and 1.4 (`run_ls.c`: `exec("ls", ...)`, `run_nosuch.c`: `exec("nosuchprog", ...)`).

## Part 1 – run

```
$ run
parent: my pid is 3
child: my pid is 4
hello from the child
parent: child 4 ended with status 0
$ run_ls               (1.3: the child becomes ls)
parent: my pid is 5
child: my pid is 6
.              1 1 1024
..             1 1 1024
README         2 2 2441
cat            2 3 37320
echo           2 4 36136
sleep          2 5 35808
args           2 6 35800
mystat         2 7 36824
find           2 8 39424
run            2 9 36408
run_ls         2 10 36408
run_nosuch     2 11 36424
pingpong       2 12 36792
primes         2 13 37096
forktest       2 14 17880
grep           2 15 40840
init           2 16 36488
kill           2 17 36048
ln             2 18 35840
ls             2 19 39376
mkdir          2 20 36096
rm             2 21 36088
sh             2 22 59656
stressfs       2 23 36928
usertests      2 24 204320
grind          2 25 51960
wc             2 26 38320
zombie         2 27 35376
logstress      2 28 38088
forphan        2 29 36840
dorphan        2 30 36304
sync           2 31 35480
console        3 32 0
parent: child 6 ended with status 0
$ run_nosuch           (1.4)
parent: my pid is 7
child: my pid is 8
exec failed
parent: child 8 ended with status 1
```

**Observe**

1. xv6 `run.c`: `fork()`, `exec("echo", args)`, `wait(&status)`. Linux `run.c`: `fork()`, `execlp("ls", ...)`, `waitpid(pid, &status, 0)`. The same three steps and the same meaning: copy the process, replace the copy's program, wait for the child. The names differ slightly only because on Linux the C library (glibc) offers variants (`execlp` searches `PATH`, `waitpid` picks a child and has options, `WEXITSTATUS` decodes the status), while xv6 gives you the bare system calls.
2. `echo` prints "hello from the child". The code of `run` only prints the `parent:` and `child:` lines; after `exec` the child's memory holds the program `echo`, which writes its arguments.
3. The status is whatever the child passes to `exit`: after a failed `exec`, the xv6 program calls `exit(1)`, and the Linux program of Lab 7 calls `exit(127)` (the shell convention for "command not found"). In xv6, `wait(&status)` gives the raw exit value, while on Linux `WEXITSTATUS` extracts it from the status word.

## Part 2 – pingpong

```
$ pingpong
10: received ping
9: received pong
```
The child (pid 10) prints "ping" first, then the parent (pid 9) prints "pong".

**Observe**

1. A pipe is one-directional: bytes written at one end can only be read at the other. With a single pipe, the parent would write the byte and then read from the same pipe, and it could read back its own byte before the child has taken it, so the child would wait forever. Two pipes (parent-to-child, child-to-parent) keep the two directions separated.
2. `read(c2p[0], &b, 1)`: the read on an empty pipe blocks until the child writes its byte (or until all write ends are closed, which is why the unused ends are closed). The final `wait(0)` makes the parent wait for the child to exit.

## Optional – primes

```
$ primes
prime 2
prime 3
prime 5
prime 7
prime 11
prime 13
prime 17
prime 19
prime 23
prime 29
prime 31
```
A chain of processes: each stage prints its first number, creates a pipe and a child, and forwards the numbers not divisible by it. Every stage closes the pipe ends it does not use, and the last write end is closed when the input ends so that the next stage sees end-of-file.
