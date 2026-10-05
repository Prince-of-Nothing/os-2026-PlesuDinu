# Lab 3 – The Command Line: Shell, Pipes and Text Filters

Environment: my own Linux laptop, GNU bash (commands run with `bash`, although my login shell is fish).
`access.log` was generated with the loop from the sheet (500 lines, first line `2026-10-05 10:01 user1 OK /page1`).

Honesty notes:
- Tab completion (1.1) and Ctrl+R (1.2) were really typed in a terminal window; the screenshot (Figure 1.1) shows the result.
- I worked out the Part 2 predictions from the expansion rules, but I did not save them before running. The predictions below are what the rules say; the "real output" column is what bash printed. They all agreed.
- The cron stretch was not done (it would change my real crontab).

## Part 1 – Move fast, find help

1.1 `ls /usr/sh<Tab>` completes the name when it is unique (on this system only `/usr/share` starts with `sh`) and `cd /et<Tab>` completes to `cd /etc/`. When several names match, the first Tab completes the common prefix and the second Tab lists all the candidates.
1.2 Ctrl+R starts a reverse search through the history; typing a few letters shows the latest command that contains them, Enter runs it.

```
$ type cd ; type ls ; type echo ; which ls
cd is a shell builtin
ls is /usr/bin/ls
echo is a shell builtin
/usr/bin/ls
$ echo $PATH | tr ':' '\n'
/home/user/.local/bin
/usr/local/bin
/usr/bin
/bin
/usr/local/sbin
/opt/android-sdk/platform-tools
/opt/cuda/bin
/var/lib/flatpak/exports/bin
/usr/bin/site_perl
/usr/bin/vendor_perl
/usr/bin/core_perl
$ nosuchprog ; echo "exit code: $?"
bash: nosuchprog: command not found
exit code: 127
```

1.4 Help without a browser:

```
$ man ls                  # searched /sort, then n; the -t entry:
     -t     sort by time, newest first; see --time
$ ls --help | head -3
Usage: ls [OPTION]... [FILE]...
List information about the FILEs (the current directory by default).
Sort entries alphabetically if none of -cftuvSUX nor --sort is specified.
$ man -k "list directory"
dir (1)              - list directory contents
ls (1)               - list directory contents
ls (1p)              - list directory contents
vdir (1)             - list directory contents
$ help cd | head -2
cd: cd [-L|[-P [-e]]] [-@] [dir]
    Change the shell working directory.
```

**Observe**

1. `cd` and `echo` are built-ins (`ls` is external, `/usr/bin/ls`; `echo` also exists as `/usr/bin/echo`, but the shell uses its own). `cd` MUST be a built-in because the current directory is a property of the shell process itself. An external program runs in a child process, so a `cd` done there would change the child's directory and disappear when the child exits, leaving the shell where it was.
2. 11 directories are in my PATH; `ls` is in `/usr/bin`.
3. A command that is not found returns exit code 127.
4. `ls -t` sorts by modification time (newest first; `man ls`: "-t sort by time, newest first").

## Part 2 – What the shell does to your line

Files: `a.c  alfa beta.txt  b.c  file1.txt  file2.txt  notes.txt`

| Command | Prediction | Real output | Note |
|---|---|---|---|
| `echo *.c` | `a.c b.c` | `a.c b.c` | same |
| `echo file?.txt` | `file1.txt file2.txt` | `file1.txt file2.txt` | same |
| `echo [a-b]*` | names starting with a or b | `a.c alfa beta.txt b.c` | same |
| `echo *.xyz` | no match, so the pattern stays | `*.xyz` | same (bash keeps the unmatched glob) |
| `ls alfa beta.txt` | two arguments, `alfa` and `beta.txt`, both missing | `ls: cannot access 'alfa': No such file or directory` and the same for `beta.txt` | same |
| `ls "alfa beta.txt"` | one argument, works | `alfa beta.txt` | same |
| `echo '$HOME' "$HOME" \$HOME` | `$HOME /home/user $HOME` | `$HOME /home/user $HOME` | same |
| `echo {1..5} ; echo $((7 * 6))` | `1 2 3 4 5` then `42` | `1 2 3 4 5` / `42` | same |
| `echo "today is $(date +%A), I am $(whoami)"` | the weekday and my user | `today is Sunday, I am user` | same |
| `touch log{1..3}.txt && ls log*` | `log1.txt log2.txt log3.txt` | one per line (not a terminal, so one name per line) | same |

**Observe**

1. For each line, the prediction, the real output and the comparison are in the table above: all ten predictions agreed with the real output.
2. The shell produced the names. Before running `echo`, bash expands `*.c` against the directory (globbing) and passes `a.c b.c` as arguments. `echo` only prints the arguments it receives.
3. Without quotes the shell splits the line on spaces, so `ls` got two arguments (`alfa` and `beta.txt`), and neither exists. Fixes: quote it `ls "alfa beta.txt"`, or escape the space `ls alfa\ beta.txt`.
4. Single quotes keep everything literal (no `$` expansion, no `$(...)`). Double quotes still allow `$VAR`, `$(...)` and `$((...))` expansion, but stop word splitting and globbing.

## Part 3 – Redirection, chaining and jobs

```
$ ls /etc /nope > out.txt 2> err.txt
$ wc -l out.txt ; cat err.txt
228 out.txt
ls: cannot access '/nope': No such file or directory
$ ls /etc /nope > all.txt 2>&1 ; head -2 all.txt ; tail -2 all.txt
ls: cannot access '/nope': No such file or directory
/etc:
xl2tpd
zsh
$ ls /etc /nope 2>&1 > rev.txt        # reversed order
ls: cannot access '/nope': No such file or directory
$ echo first > notes.md ; echo second >> notes.md ; cat notes.md
first
second
$ wc -l < access.log ; wc -l access.log
500
500 access.log
$ ls /nope 2> /dev/null || echo "failed with code $?"
failed with code 2
$ mkdir -p tmp && cd tmp && echo "I am in $(pwd)" ; cd ~/os-lab3
I am in /home/user/os-lab3/tmp
$ sleep 100 & jobs ; kill %1 ; jobs
[1]+  Running                    sleep 100 &
[1]+  Terminated                 sleep 100
```

The error message of `ls` is the first line of `all.txt` (stderr is written at once, the listing is buffered); in the reversed order the error message appears on the terminal and not in the file.

**Observe**

1. The error message went to `err.txt` (stderr, fd 2); the listing went to `out.txt` (stdout, fd 1, 228 lines).
2. `> all.txt 2>&1`: first stdout is pointed at the file, then stderr is made a copy of stdout, so both go to the file. `2>&1 > all.txt`: stderr is first copied to where stdout points now (the terminal), and only then stdout is moved to the file, so the error still appears on screen. I tried it: the error was printed on the terminal and the file had the 228 listing lines only. Redirections are processed left to right.
3. With `< access.log` the shell opens the file, and `wc` reads from stdin and does not know a name. With `wc -l access.log`, `wc` opens the file itself and prints its name.
4. `;` runs the next command always, one after another. `&&` runs the next one only if the previous succeeded (exit code 0). `||` runs the next one only if the previous failed (non-zero).

## Part 4 – One-liners (the commands are in `oneliners.sh`)

| Q | Answer | Command |
|---|---|---|
| Q1 | **100** failed requests | `grep -c FAIL access.log` |
| Q2 | **4** pages: `/page0 /page1 /page2 /page3` | `cut -d' ' -f5 access.log \| sort -u` |
| Q3 | 125 each (`/page0`..`/page3`; 4 x 125 = 500 ✓) | `cut -d' ' -f5 access.log \| sort \| uniq -c` |
| Q4 | **user3 and user5**, 15 failures each (tie) | `grep FAIL access.log \| cut -d' ' -f3 \| sort \| uniq -c \| sort -rn` |
| Q5 | user3 made **72** requests, **15** failed | `grep -c ' user3 '`, then `grep ' user3 ' \| grep -c FAIL` |
| Q6 | `10:10 user0`, `10:15 user5`, `10:20 user3` | `grep FAIL access.log \| tail -3 \| cut -d' ' -f2,3` |
| Q7 | 34 `/usr/bin/nologin`, 1 `/usr/bin/git-shell`, 1 `/usr/bin/bash`, 1 `/bin/fish` | `cut -d: -f7 /etc/passwd \| sort \| uniq -c \| sort -rn` |
| Q8 | 227 vs 228, see below | `ls /etc \| wc -l ; ls -l /etc \| wc -l` |

Check: the failures per user are 14, 14, 14, 15, 14, 15, 14 = 100 = Q1 ✓.

Q8: my prediction was that `ls -l` prints an extra first line `total N` (the number of disk blocks), which is not a file; the output confirmed it (`total 1176` is the first line). So the long listing has exactly one line more than the number of entries (228 vs 227).

Stretch (grep -E): `grep -E ' 10:[0-5]0 .* FAIL ' access.log | wc -l` gives **50** (every minute ending in 0 comes from a request number divisible by 10, and those are always FAIL).

## Part 5 – Your first script

`report.sh` (also in this folder) prints the totals, then a failure count for each of `user0` to `user6`:

```
$ ./report.sh access.log
500 requests, 100 failed
user0: 14 failures
user1: 14 failures
user2: 14 failures
user3: 15 failures
user4: 14 failures
user5: 15 failures
user6: 14 failures
$ ./report.sh nope.log ; echo "exit code: $?"
no such file: nope.log
exit code: 1
```

**Observe**

1. `#!/bin/bash` is the "shebang": it tells the kernel which interpreter must run the file. Without `chmod +x` the file has no execute permission, so `./report.sh` fails with `Permission denied` (I tried it on a test script).
2. The shell searches only the directories in `$PATH` for a bare name, and the current directory is not in it, so `report.sh` gives `command not found`. `./report.sh` gives an explicit path, so no search is done.
3. `>&2` writes the message on stderr, so it is not mixed with the normal output when stdout is redirected or piped. `exit 1` reports failure to the caller (so `&&`, `||` and `$?` work); the default exit code of a script would be 0, which would hide the error.

## Wrap-up

Everything in `oneliners.sh` runs with `bash oneliners.sh` inside `~/os-lab3` and gives the answers above.
