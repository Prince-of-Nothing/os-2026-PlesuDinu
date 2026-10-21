# Lab 7 – Three Small Programs: Processes, Redirection, a Pipe

Environment: my own Linux laptop, gcc with `-Wall -Wextra` (no warnings). Source files in this folder: `run.c`, `zombie.c`, `redirect.c`, `pipeline.c`, `pipeline3.c` (optional), plus the variants `run_date.c`, `run_nosuch.c` (Part 1) and `pipe_broken.c` (Part 4.3). The outputs below are the ones in the screenshots of the report (Nov 29). PIDs differ on every run. The STAT column shows an extra `<` (e.g. `S<`, `Z<`): it means the process runs with a negative nice value (a higher priority), which my desktop session gives to the commands I start; it has nothing to do with the exercise, so ignore it.

## Part 1 – fork + exec + wait

```
$ gcc -Wall -Wextra -o run run.c ; ./run
parent: my PID is 219017
child: my PID is 219018, my parent is 219017
total 48
-rw-r--r-- 1 user user  1026 Nov 29 22:50 pipeline.c
-rw-r--r-- 1 user user  1196 Nov 29 22:50 pipeline3.c
-rw-r--r-- 1 user user   702 Nov 29 22:50 redirect.c
-rwxr-xr-x 1 user user 16496 Nov 29 22:50 run
-rw-r--r-- 1 user user   926 Nov 29 22:50 run.c
-rw-r--r-- 1 user user   924 Nov 29 22:50 run_date.c
-rw-r--r-- 1 user user   936 Nov 29 22:50 run_nosuch.c
-rw-r--r-- 1 user user   993 Nov 29 22:50 zombie.c
parent: child 219018 ended with status 0
$ gcc -Wall -Wextra -o run_date run_date.c ; ./run_date        (execlp("date", ...))
parent: my PID is 219050
child: my PID is 219051, my parent is 219050
Sun Nov 29 22:50:41 EET 2026
parent: child 219051 ended with status 0
$ gcc -Wall -Wextra -o run_nosuch run_nosuch.c ; ./run_nosuch  (execlp("nosuchprog", ...))
parent: my PID is 219145
child: my PID is 219146, my parent is 219145
exec: No such file or directory
parent: child 219146 ended with status 127
```

**Observe**

1. `execlp` replaces the child's program with a new one, and a successful `exec` never returns: the code after it is gone with the old program image. `perror("exec")` is reached only when `exec` fails, as with `nosuchprog` (no such file in `PATH`), and then `exit(127)` runs.
2. The child prints 219017 as "my parent": the PID of the parent process (the first line "parent: my PID is 219017"), the one that called `fork`.
3. With `ls` the parent sees status 0 (success); with `nosuchprog` it sees status 127, the value the child passed to `exit(127)` (the shell convention for "command not found").

## Part 2 – A zombie, on purpose

`zombie.c` is `run.c` with `sleep(20);` added before `waitpid`. While the parent sleeps (2 seconds after the start):

```
$ gcc -Wall -Wextra -o zombie zombie.c
$ ./zombie > /dev/null &
[1] 219325
$ ps -o pid,ppid,stat,cmd -p $! --ppid $!
    PID    PPID STAT CMD
 219325  218886 S<   ./zombie
 219326  219325 Z<   [ls] <defunct>
$ sleep 20
[1]+  Done                    ./zombie > /dev/null
$ ps -o pid,ppid,stat,cmd -p $! --ppid $!
    PID    PPID STAT CMD
```

20 seconds later (after `waitpid` and the end of the program) the same `ps` shows no process at all, only the header.

**Observe**

1. `ls` has `Z` in STAT: it is a zombie (defunct). The process has finished and released its memory, but its entry in the process table stays because the parent has not yet collected its exit status with `wait`. It is shown as `[ls] <defunct>`, and its PPID (219325) is the sleeping parent `./zombie`.
2. No, the `[ls] <defunct>` line is gone. The `waitpid(pid, &status, 0)` line (after the `sleep(20)`) made it disappear: `wait` reads the exit status and the kernel removes the entry (the process is "reaped"). The parent then exits too.

## Part 3 – Redirection: ls -l > out.txt

```
$ gcc -Wall -Wextra -o redirect redirect.c ; ./redirect
open gave descriptor 1
done: the listing is in out.txt
$ head -3 out.txt
total 128
-rw-r--r-- 1 user user     0 Nov 29 22:51 out.txt
-rw-r--r-- 1 user user  1026 Nov 29 22:50 pipeline.c
```

**Observe**

1. `open` gave descriptor **1**. The call returns the smallest free descriptor number, and the child had just done `close(1)`, so 1 was the smallest free one (0 and 2 are still open).
2. `ls` writes to descriptor 1 as always, but in the child descriptor 1 now points to the file `out.txt`, not to the terminal. The redirection is set up by the shell (here, by the child) *before* `exec`, and descriptors survive `exec`, so `ls` never knows.
3. I would close descriptor **2** (stderr) before `open`, so that the file gets number 2 (that is `2> err.txt`).

## Part 4 – A pipe: ls /etc | wc -l

```
$ gcc -Wall -Wextra -o pipeline pipeline.c ; ./pipeline
227
$ ls /etc | wc -l
227
```

Broken on purpose: `pipe_broken.c` is `pipeline.c` with the parent's `close(p[1]);` (line 33) turned into a comment:

```
$ sed '33s|close(p\[1\]);|// close(p[1]);|' pipeline.c > pipe_broken.c ; gcc -Wall -Wextra -o pipe_broken pipe_broken.c
$ ./pipe_broken &
[1] 219763
$ sleep 3 ; ps -o pid,ppid,stat,cmd --ppid $!
    PID    PPID STAT CMD
 219765  219763 S<   wc -l
$ ls -l /proc/$(pgrep -n -x wc)/fd/0
lr-x------ 1 user user 64 Nov 29 22:52 /proc/219765/fd/0 -> 'pipe:[2315496]'
$ kill $!
$ 227

[1]+  Terminated              ./pipe_broken
```

`ls` is gone (it ended, and the parent's first `wait` reaped it); only `wc` is left, sleeping (`S`) on the pipe. Only when the parent was killed, and with it the last write end of the pipe, did `wc` print `227` and end.

**Observe**

1. Yes: both print 227.
2. `wc` never ends; `ls` ends normally after writing its listing.
3. `wc` is waiting for end-of-file on its input: `read` on a pipe returns 0 (EOF) only when **all** write ends of the pipe are closed, and the parent still holds its copy of `p[1]`, so `wc` keeps waiting for more data that never comes.

## Optional – three stages

`pipeline3.c` (`ls /usr/bin | grep x | wc -l`, two pipes, three children, every process closes all four pipe ends):

```
$ gcc -Wall -Wextra -o pipeline3 pipeline3.c ; ./pipeline3
383
$ ls /usr/bin | grep x | wc -l
383
```
