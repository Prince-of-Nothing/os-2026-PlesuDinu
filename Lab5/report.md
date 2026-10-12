# Lab 5 – The File System with Your Own Hands (Linux)

Environment: my own Linux laptop, normal user (`whoami` = `user`, not root). The root file system is **btrfs** (not ext4), which changes a few numbers; I point those out. Working folder `~/os-lab5`. All outputs below are real.

## Part 1 – The tree and the file types

```
$ ls -ld /etc /etc/passwd /bin /dev/null /tmp
lrwxrwxrwx   1 root root    7 Oct 12  2025 /bin -> usr/bin
crw-rw-rw-   1 root root 1, 3 Nov 29 11:46 /dev/null
drwxr-xr-x   1 root root 4244 Nov 29 13:16 /etc
-rw-r--r--   1 root root 2177 Oct 23 09:51 /etc/passwd
drwxrwxrwt 318 root root 7120 Nov 29 23:08 /tmp
$ file /usr/bin/ls /etc/passwd /bin
/usr/bin/ls: ELF 64-bit LSB pie executable, x86-64, version 1 (SYSV), dynamically linked, interpreter /lib64/ld-linux-x86-64.so.2, BuildID[sha1]=d572a7b5009dbbcb275c2e516be58e706ae248a9, for GNU/Linux 4.4.0, stripped
/etc/passwd: ASCII text
/bin:        symbolic link to usr/bin
$ du -sh /var/log 2>/dev/null ; du -sh /usr 2>/dev/null
51M	/var/log
20G	/usr
```

Added on Dec 7 (no screenshot) to show a character device and a block device side by side:

```
$ ls -l /dev/null /dev/nvme0n1 /dev/nvme0n1p4
crw-rw-rw- 1 root root   1, 3 Dec  7 11:11 /dev/null
brw-rw---- 1 root disk 259, 0 Dec  7 11:11 /dev/nvme0n1
brw-rw---- 1 root disk 259, 4 Dec  7 11:11 /dev/nvme0n1p4
```

**Observe**

1. `/etc` = `d` (directory); `/etc/passwd` = `-` (regular file); `/bin` = `l` (symbolic link); `/dev/null` = `c` (character device); `/tmp` = `d` (directory; the `t` at the end is the sticky bit).
2. `/bin` is a symbolic link to `usr/bin` (the "merged /usr" layout; `/sbin` and `/lib` are also links).
3. Character device: `/dev/null` (also `/dev/console`, `/dev/autofs`). Block device: `/dev/nvme0n1` (the whole SSD; `b` in `brw-rw----`, major 259) and its partitions `/dev/nvme0n1p1`...
4. `/usr` (20 GB) is much bigger than `/var/log` (51 MB), about 400 times.

## Part 2 – Inodes and links

```
$ echo hello > notes.txt ; stat notes.txt
  File: notes.txt
  Size: 6         	Blocks: 8          IO Block: 4096   regular file
Device: 0,39	Inode: 609358      Links: 1
Access: (0644/-rw-r--r--)  Uid: ( 1000/    user)   Gid: ( 1000/    user)
Access: 2026-11-29 23:10:59.637877691 +0200
Modify: 2026-11-29 23:10:59.638788816 +0200
Change: 2026-11-29 23:10:59.638788816 +0200
 Birth: 2026-11-29 23:10:59.637877691 +0200
$ ln notes.txt hard.txt ; ls -li notes.txt hard.txt
609358 -rw-r--r-- 2 user user 6 Nov 29 23:10 hard.txt
609358 -rw-r--r-- 2 user user 6 Nov 29 23:10 notes.txt
$ rm notes.txt ; cat hard.txt ; ls -li hard.txt
hello
609358 -rw-r--r-- 1 user user 6 Nov 29 23:10 hard.txt
$ ln -s hard.txt soft.txt ; ls -li hard.txt soft.txt
609358 -rw-r--r-- 1 user user 6 Nov 29 23:10 hard.txt
609363 lrwxrwxrwx 1 user user 8 Nov 29 23:11 soft.txt -> hard.txt
$ cat soft.txt ; rm hard.txt ; cat soft.txt ; ls -l soft.txt
hello
cat: soft.txt: No such file or directory
lrwxrwxrwx 1 user user 8 Nov 29 23:11 soft.txt -> hard.txt
$ mkdir d ; ls -ld d ; mkdir d/x d/y ; ls -ld d
drwxr-xr-x 1 user user 0 Nov 29 23:11 d
drwxr-xr-x 1 user user 4 Nov 29 23:11 d
$ echo x > one.txt ; ls -l one.txt ; du -h one.txt
-rw-r--r-- 1 user user 2 Nov 29 23:11 one.txt
4.0K	one.txt
$ truncate -s 1G big.img ; ls -lh big.img ; du -h big.img
-rw-r--r-- 1 user user 1.0G Nov 29 23:11 big.img
0	big.img
```

Directory link counts on tmpfs (`/dev/shm`), because btrfs always shows 1:

```
$ mkdir -p /dev/shm/os-lab5 && cd /dev/shm/os-lab5
$ mkdir d ; stat -c '%h %n' d
2 d
$ mkdir d/x d/y ; stat -c '%h %n' d
4 d
$ cd ~/os-lab5 ; rm -r /dev/shm/os-lab5
```

**Observe**

1. `Inode: 609358` is the inode number, and `Links: 1` (the second column of `ls -l`, right after the permissions) is the number of names (hard links) the file has.
2. A name is just a directory entry that points to an inode. `ln` added a second entry for inode 609358 (link count 2). `rm notes.txt` only removes that name (`unlink`) and decrements the link count to 1; the data and the inode are freed only when the count reaches 0 (and nobody has the file open). `hard.txt` still pointed to the inode.
3. A symbolic link is a separate file (it has its own inode, 609363) that stores a path. After `rm hard.txt` the path `hard.txt` points to nothing, so `cat` fails (a dangling link), but `soft.txt` itself still exists. Its size is 8 because it stores the 8 characters of the target name `hard.txt`.
4. On tmpfs: a new directory has 2 links: its own name in the parent (`d`), and the `.` entry inside it. Each subdirectory adds one more, its `..` entry points to `d`, so with `x` and `y` we get 2 + 2 = 4. (btrfs does not keep this convention and reports 1 for every directory.)
5. Space is allocated in blocks (4 KiB here): the 2-byte file takes one whole block, so `du` shows 4.0K, while `ls -l` shows the logical size (2). `truncate -s 1G` creates a *sparse* file: the size is 1 GB but no block is allocated, so `du` shows 0 (reading it returns zeros).

## Part 3 – Permissions

```
$ echo secret > s.txt
$ chmod 600 s.txt ; ls -l s.txt ; chmod 000 s.txt ; cat s.txt
-rw------- 1 user user 7 Nov 29 23:12 s.txt
cat: s.txt: Permission denied
$ chmod u+r s.txt ; cat s.txt ; umask ; touch new.txt ; mkdir newdir ; ls -ld new.txt newdir
secret
0022
-rw-r--r-- 1 user user 0 Nov 29 23:12 new.txt
drwxr-xr-x 1 user user 0 Nov 29 23:12 newdir
```

Box experiment (my prediction, then the result):

| step | prediction | result |
|---|---|---|
| `chmod u=r,go= box` ; `ls box` | works: r lets me read the names | `f` |
| `cat box/f` | fails: no x, I cannot go through the directory | `cat: box/f: Permission denied` |
| `chmod u=x,go= box` ; `ls box` | fails: no r, cannot list | `ls: cannot open directory 'box': Permission denied` |
| `cat box/f` | works: x allows access by a known name | `hi` |

```
$ ls -l /usr/bin/passwd ; ls -ld /tmp
-rwsr-xr-x 1 root root 88984 Jul 31 22:01 /usr/bin/passwd
drwxrwxrwt 318 root root 7120 Nov 29 23:08 /tmp
$ cat /etc/shadow ; ls -l /etc/shadow
cat: /etc/shadow: Permission denied
-rw------- 1 root root 1039 Oct 23 09:51 /etc/shadow
```

**Observe**

1. `600` = `rw-------` (a private file such as an SSH key or `/etc/shadow`); `644` = `rw-r--r--` (normal document, everybody can read, only the owner writes); `755` = `rwxr-xr-x` (programs and directories that everybody may use); `700` = `rwx------` (a private directory, such as `~/.ssh`).
2. The kernel checks the permission bits of the class that applies to the process (owner, group or other). With `000` the owner class has no bits either, so the owner is denied too. Ownership only gives the right to change the mode with `chmod`, which is why `chmod u+r` brought the access back.
3. umask is `0022`: it removes the write bit for group and others from the default modes (666 for files, 777 for directories). So `new.txt` = 644 (`rw-r--r--`) and `newdir` = 755 (`rwxr-xr-x`).
4. On a directory, `r` allows reading the list of names (`ls`), and `x` allows to enter/traverse it, i.e. to reach an entry by name (`cat box/f`, `cd`). With only `r` I see the names but cannot open anything inside, with only `x` I cannot list, but I can open a file if I know its name.
5. `s` in `-rwsr-xr-x` is setuid: when run, the program takes the identity (effective uid) of its owner, root, not of whoever starts it. `passwd` needs it because it must write `/etc/shadow`, which only root can change (`-rw-------`), while a normal user must be able to change their own password. `t` in `/tmp` is the sticky bit: everybody can create files there, but only the file's owner (or root) can delete or rename them.

## Part 4 – Disks and the kernel as files

```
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
$ df -h /
Filesystem      Size  Used Avail Use% Mounted on
/dev/nvme0n1p4  651G  146G  504G  23% /
$ mount | grep " / "
/dev/nvme0n1p4 on / type btrfs (rw,noatime,compress=zstd:1,ssd,discard=async,space_cache=v2,subvolid=256,subvol=/@)
$ grep -c processor /proc/cpuinfo
12
$ head -3 /proc/meminfo
MemTotal:       16053228 kB
MemFree:         2111368 kB
MemAvailable:    3907236 kB
$ head -5 /proc/self/status
Name:	head
Umask:	0022
State:	R (running)
Tgid:	229628
Ngid:	0
```

**Observe**

1. Disk `nvme0n1` (1.8 TB) has 5 partitions: p1 2.1 GB (`/boot/efi`, EFI system partition), p2 16 MB, p3 698 GB, p4 650 GB (mounted at `/`, type btrfs) and p5 512 GB. A 15.3 GB `zram0` device is used as swap.

```
nvme0n1  (NVMe SSD, 1.8T, /dev/nvme0n1)
+--------+------+---------+------------------------------+---------+
|  p1    |  p2  |   p3    |              p4              |   p5    |
| 2.1G   | 16M  |  698G   |            650.4G            |  512G   |
| vfat   |      |  ntfs   |  btrfs, mounted at /         |  ext4   |
| /boot/ |      |         |  (subvolumes: /home, /var/.. |         |
|  efi   |      |         |   all on this partition)     |         |
+--------+------+---------+------------------------------+---------+
zram0 (15.3G, in RAM) -> swap
```
2. The root file system is 23% full (146 GB used of 651 GB, 504 GB available).
3. 12 logical CPUs (`processor` appears 12 times in `/proc/cpuinfo`) and `MemTotal` 16053228 kB, about 15.3 GiB (16 GB) of RAM.
4. `Name: head`. `/proc/self` always refers to the process that reads it, and the process that opened the file is `head` itself.

## Stretch (a), (b), (c)

**(a) Magic numbers.** `gzip -c /etc/passwd > notes.txt ; file notes.txt` says `gzip compressed data`, and `xxd` shows `1f8b 08...`: the first bytes `1f 8b` (plus `08` = deflate) are the gzip magic number. `file` ignores the file name and looks at these bytes.

**(b) Setuid programs.** `find / -xdev -perm -4000 -type f` found 26 files, such as `passwd`, `su`, `sudo`, `mount`, `umount`, `chsh`, `chfn`, `newgrp`, `gpasswd`, `crontab`, `pkexec`. Not typical for a classic list: `fusermount3`, `mount.nfs`, `mount.cifs`, `nvidia-modprobe`, `qemu-bridge-helper`, and `chrome-sandbox` of Electron apps (`/usr/lib/electron42/`, `electron44/`, `claude-desktop/`). Each setuid-root program is attack surface, so I note the sandbox helpers.

**(c) Deleting an open file.** I created `bigfile` (50 MB), opened it with `exec 3< bigfile`, then removed it:
```
$ dd if=/dev/zero of=bigfile bs=1M count=50 2>/dev/null ; ls -l bigfile
-rw-r--r-- 1 user user 52428800 Nov 29 23:13 bigfile
$ exec 3< bigfile ; rm bigfile ; ls -l /proc/$$/fd | grep bigfile
lr-x------ 1 user user 64 Nov 29 23:14 3 -> /home/user/os-lab5/bigfile (deleted)
$ exec 3<&-
```
The name is gone but the file (inode) is still alive because a process holds it open; the link says `(deleted)`. The space is really freed when the last open descriptor is closed (`exec 3<&-`). (On my btrfs the `df` output did not visibly change between the two points, so I do not claim a number here.)

(d) was not done (it needs `sudo mount`).
