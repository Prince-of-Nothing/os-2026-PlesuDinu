# Lab 4 – The xv6 Shell from the Outside: notes

Environment: my own Linux laptop; bash 5.x for the "bash" column, a fresh clone of upstream xv6-riscv (commit f780d78) for the "xv6" column. Commands were typed into xv6's console through QEMU (real output).

## Part 1 – sleep on the current xv6

`grep -n "pause\|sleep" user/user.h` shows `int pause(int);` and there is no `sleep(int)` declaration, so this tree uses the new name. `user/sleep.c` calls `pause(atoi(argv[1]))` and `$U/_sleep\` is in UPROGS (see `Makefile`). In xv6: `sleep 20` pauses and then returns to the prompt, and `sleep` alone prints `usage: sleep <ticks>`.

## Part 2 – bash versus the xv6 shell

| Command | Tests | bash | xv6 |
|---|---|---|---|
| `echo hello > f ; cat < f` | redirection | `hello` | `hello` (same: `sh.c` has REDIR for `<`, `>`, `>>`) |
| `ls \| grep READ` | pipe | `README` | `README         2 2 2441` (the xv6 `ls` also prints type, inode and size) |
| `(echo a; echo b) \| wc` | grouping, list | `2 2 4` | `2 2 4` (works: parentheses and `;` are parsed) |
| `echo one ; echo two` | sequence | `one` / `two` | `one` / `two` |
| `echo bg &` | background | prints `bg` | prints `bg` (the prompt `$` and `bg` interleave, because the shell does not wait) |
| `ls *` | globbing | lists all files of the folder | `ls: cannot open *`: the star reaches `ls` unchanged and there is no file named `*` |
| `echo $HOME` | variables | `/home/user` | `$HOME` (printed literally, no variables) |
| `echo "a b"` | quotes | `a b` | `"a b"` (the quote characters are printed; the shell has no quoting) |
| `mkdir d ; cd d ; ls ..` | PATH / cd | works (`cd` is a builtin of bash) | `exec cd failed`: inside a `;` list `cd` is run as a program, and there is none. When typed alone, `cd d` works, but then `ls` fails (see Observe 2) |
| arrow up, Tab, Ctrl+R | history, completion | all work | not tested interactively: I drove the console from a script, and `sh.c` reads lines with `gets` only, with no history or completion code |

### Observe (Part 2)

1. Both have: running programs, arguments, `<` `>` `>>` redirection, pipes `|`, sequences `;`, background `&`, parentheses, and a built-in `cd`. Only bash has: globbing (`*`, `?`), variables (`$HOME`), quotes, `&&` and `||`, history and completion, scripting (`if`, `for`), job control, and `~`.
2. xv6 has no `PATH`: `exec("ls")` opens the file `ls` in the current directory, and the programs live in `/` (the root of the file system), so after `cd d` there is no `ls` there, and `exec ls failed` is printed. Ways around it: run it with a path, `../ls ..` or `/ls` (I did, and `/ls` listed `d` itself), or go back with `cd ..` first.
3. I would miss history and tab completion, and `$VARIABLES`, most in daily work (long names and repeated commands). The easiest feature to add would be a PATH-like search: when `exec` fails, the shell can try the same name in `/`, a few lines in `runcmd`. Globbing is harder: the shell would have to read directories and match patterns before calling `exec`. History and completion need a line editor that reads single keys, which xv6's console input (one line at a time) does not give.

## Part 3 – who expands `*`?

Same program in both systems (`args.c` for xv6, `args_linux.c` for Linux).

xv6:
```
$ args one   two three
argc = 4
argv[0] = [args]
argv[1] = [one]
argv[2] = [two]
argv[3] = [three]
$ args *.c "x y"
argc = 4
argv[0] = [args]
argv[1] = [*.c]
argv[2] = ["x]
argv[3] = [y"]
$ args $HOME
argc = 2
argv[0] = [args]
argv[1] = [$HOME]
$ args 'single quoted'
argc = 3
argv[0] = [args]
argv[1] = ['single]
argv[2] = [quoted']
```

bash on Linux (folder with `a.c b.c`):
```
$ ./args one   two three
argc = 4
argv[0] = [./args]
argv[1] = [one]
argv[2] = [two]
argv[3] = [three]
$ ./args *.c "x y"
argc = 4
argv[0] = [./args]
argv[1] = [a.c]
argv[2] = [b.c]
argv[3] = [x y]
$ ./args $HOME
argc = 2
argv[0] = [./args]
argv[1] = [/home/user]
$ ./args "single quoted"
argc = 2
argv[0] = [./args]
argv[1] = [single quoted]
```

**Observe**

1. For `args *.c "x y"` xv6 gave argc = 4 (`*.c`, `"x`, `y"`), Linux gave argc = 4 as well (`a.c`, `b.c`, `x y`), but with different content: xv6 passes the star and the quote characters through and splits `x y` in two; bash replaced `*.c` by two file names and delivered `x y` as one argument (the count is the same only by coincidence).
2. The shell does both, not the program and not the kernel. The kernel only copies the final argv array into the new process (`exec`). On Linux bash does the globbing and removes the quotes before calling `exec`; xv6's shell does neither.
3. Runs of spaces are separators only, so `one   two   three` gives three arguments in both shells and the extra spaces disappear.

## Part 4 – reading `user/sh.c`

`wc -l user/sh.c` = 499 lines.

1. Five kinds (`#define`, sh.c lines 8-12): `EXEC` (a plain command with arguments), `REDIR` (`<`, `>`, `>>`), `PIPE` (`|`), `LIST` (`;`, and also `( )` grouping), `BACK` (`&`).
2. `cd` is handled in `main` (sh.c about line 166): `if (cmd[0]=='c' && cmd[1]=='d' && cmd[2]==' ') chdir(...)`, in the shell process itself, with the comment "Chdir must be called by the parent, not the child". It cannot be a separate program, because the current directory belongs to the process: a child that changes directory dies and leaves the shell where it was. It also explains `exec cd failed` inside a `;` list: that case is parsed by `runcmd` in a forked child, and `cd` is not a program.
3. `grep -n "'\*'\|'\$'" user/sh.c` finds nothing: there is no code for `*` or `$` (the only special characters are `< | > ( ) ; &` and spaces/tabs, see `gettoken`). That explains Part 2: `ls *` does not glob, `$HOME` and quotes are not interpreted, which is why xv6's shell is only 499 lines.
