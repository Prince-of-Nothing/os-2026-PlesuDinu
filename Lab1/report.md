# Lab 1 – The OS as a Resource Manager (Linux)

Environment: all commands were run on my own Linux laptop (Arch-based CachyOS, kernel 7.3.5, x86_64), not on the course VM.
Because of that, some values differ from what a small VM would show (btrfs instead of ext4, zram swap, a lot of RAM).

```
$ mkdir -p ~/os-lab1 && cd ~/os-lab1
$ whoami
user
$ uname -a
Linux GwakAm 7.3.5-2-cachyos #1 SMP PREEMPT_DYNAMIC Fri, 20 Nov 2026 19:34:15 +0000 x86_64 GNU/Linux
$ uptime
 21:53:12 up 10:08,  1 user,  load average: 0.46, 0.53, 0.45
```

## Part 1 – Files and directories (file management)

```
$ mkdir demo && cd demo
$ echo "hello operating systems" > note.txt
$ cp note.txt copy.txt ; mv copy.txt renamed.txt ; ls -l
total 8
-rw-r--r-- 1 user user 24 Nov 29 21:53 note.txt
-rw-r--r-- 1 user user 24 Nov 29 21:53 renamed.txt
$ rm renamed.txt
$ chmod 600 note.txt ; ls -l note.txt
-rw------- 1 user user 24 Nov 29 21:53 note.txt
```

**Observe**

1. The files are owned by user `user` and belong to group `user` (my private primary group; `id` shows `uid=1000(user) gid=1000(user)`).
2. `-rw-------`: the first character `-` means a regular file (not a directory `d` or link `l`). The next three `rw-` are the owner's rights (read + write, no execute). The following `---` (group) and `---` (others) give no rights at all. So only the owner can read or write `note.txt`.
3. `/etc` holds system-wide configuration files (e.g. `arch-release`, `anacrontab`). `/home` holds the personal directories of the users. (Also: `/dev` holds device files, `/proc` is the kernel's view of processes.)

Interesting output: the root directory of this system (only the symbolic links are shown, selected with `grep`).

```
$ ls -la / | grep ' -> '
lrwxrwxrwx   1 root root    7 Oct 12  2025 bin -> usr/bin
lrwxrwxrwx   1 root root    7 Oct 12  2025 lib -> usr/lib
lrwxrwxrwx   1 root root    7 Oct 12  2025 lib64 -> usr/lib
lrwxrwxrwx   1 root root    7 Oct 12  2025 sbin -> usr/bin
```

On this system the classic directories `bin`, `lib` and `sbin` are symbolic links into `/usr`.

## Part 2 – Processes (process management)

```
$ ps aux | wc -l
408
$ ps -p 1 -o pid,comm
    PID COMMAND
      1 systemd
$ sleep 300 & PID=$!
[1] 180055
$ jobs
[1]+  Running                    sleep 300 &
$ ps -ef | grep '[s]leep 300'
user      180055  179767  0 21:53 pts/9    00:00:00 sleep 300
$ grep State /proc/$PID/status
State:	S (sleeping)
$ kill $PID
$
[1]+  Terminated                 sleep 300
```

**Observe**

1. PID 1 is `systemd` (`/usr/lib/systemd/systemd`), the first user-space process started by the kernel. It starts and supervises all the other services, and it adopts orphan processes.
2. `ps aux | wc -l` printed 408 lines (407 processes plus the header line) on my idle desktop. Many of them are kernel threads shown in brackets, like `[kthreadd]`.
3. `State: S (sleeping)`. The process is waiting for its timer (it is blocked in `sleep`) and uses no CPU.

Interesting output: the kernel exposes each process as a directory of files (shown for a new `sleep 300`, so its PID differs from the one above). The `PPid` is the shell that started `sleep`.

```
$ sleep 300 & PID=$!
[1] 180176
$ ls /proc/$PID/ | head -12
arch_status
attr
autogroup
auxv
cgroup
clear_refs
cmdline
comm
coredump_filter
cpu_resctrl_groups
cwd
environ
$ grep -E "^(Name|State|PPid)" /proc/$PID/status
Name:	sleep
State:	S (sleeping)
PPid:	179767
$ kill $PID
$
[1]+  Terminated                 sleep 300
```

## Part 3 – Memory (memory management)

```
$ free -h
               total        used        free      shared  buff/cache   available
Mem:            15Gi       9.7Gi       1.3Gi       1.8Gi       6.0Gi       5.6Gi
Swap:           15Gi       1.3Gi        13Gi
$ sleep 300 & PID=$!
[1] 180316
$ grep VmRSS /proc/$PID/status
VmRSS:	    2468 kB
$ kill $PID
$
[1]+  Terminated                 sleep 300
```

**Observe**

1. Total RAM is about 15 GiB (`MemTotal: 16053228 kB`). Only 1.3 GiB is "free", but 5.6 GiB is "available", because 6.0 GiB is used by the page cache (`buff/cache`) that the OS can drop when programs need memory.
2. Swap is disk (or compressed RAM) space the OS uses to push out rarely used pages when RAM is short. Here it is 15 GiB, and it is a `zram0` device (compressed memory), with 1.3 GiB used at this moment (the desktop pushed some pages out).
3. A bare `sleep` has `VmRSS` of 2468 kB (about 2.4 MB). That is larger than I expected for a program that does nothing, but most of it is the shared C library and the dynamic loader mapped into the process, shared with other processes.

## Part 4 – Devices and storage (I/O management)

```
$ df -h /
Filesystem      Size  Used Avail Use% Mounted on
/dev/nvme0n1p4  651G  146G  504G  23% /
$ lsblk
NAME        MAJ:MIN RM   SIZE RO TYPE MOUNTPOINTS
zram0       253:0    0  15.3G  0 disk [SWAP]
nvme0n1     259:0    0   1.8T  0 disk
├─nvme0n1p1 259:1    0   2.1G  0 part /boot/efi
├─nvme0n1p2 259:2    0    16M  0 part
├─nvme0n1p3 259:3    0   698G  0 part
├─nvme0n1p4 259:4    0 650.4G  0 part /var/tmp
│                                     /var/cache
│                                     /var/log
│                                     /srv
│                                     /root
│                                     /home
│                                     /
└─nvme0n1p5 259:5    0   512G  0 part
$ mount | grep " / "
/dev/nvme0n1p4 on / type btrfs (rw,noatime,compress=zstd:1,ssd,discard=async,space_cache=v2,subvolid=256,subvol=/@)
$ ls -l /dev | head
total 0
crw-------   1 root root    10, 262 Nov 29 11:46 acpi_thermal_rel
crw-r--r--   1 root root    10, 235 Nov 29 11:46 autofs
drwxr-xr-x   2 root root        180 Nov 29 11:46 block
crw-rw----   1 root disk    10, 234 Nov 29 11:46 btrfs-control
drwxr-xr-x   3 root root         60 Nov 29 11:44 bus
drwxr-xr-x   2 root root       5560 Nov 29 13:16 char
crw-------   1 root root     5,   1 Nov 29 11:46 console
lrwxrwxrwx   1 root root         11 Nov 29 11:44 core -> /proc/kcore
drwxr-xr-x  14 root root        280 Nov 29 11:44 cpu
ls: write error: Broken pipe
```

**Observe**

1. `/` is mounted on `/dev/nvme0n1p4`, partition 4 of the NVMe SSD `nvme0n1`. The filesystem type is btrfs (from `mount`).
2. `/dev/nvme0n1` is the whole NVMe SSD (the partitions are `/dev/nvme0n1p1` to `p5`). `/dev/console` is the system console: a character device, the `c` in `crw-------`.
3. "Everything is a file" means the OS gives disks, terminals and even process information the same file interface (open/read/write), so the same tools (`ls`, `cat`) work on regular files, devices (`/dev/...`) and kernel data (`/proc/...`).

## Wrap-up

The operating system manages four resources: files, processes, memory and devices (storage). I saw files with `ls -l` and `chmod`, processes with `ps aux`, `kill` and `/proc/$PID/status`, memory with `free -h` and `VmRSS`, and devices and storage with `df -h`, `lsblk` and `ls -l /dev`. The interesting outputs I chose are the symbolic links in `/` (Part 1), `/proc/$PID/` (Part 2), "available" against "free" in `free -h` (Part 3) and the entries of `/dev` (Part 4).
