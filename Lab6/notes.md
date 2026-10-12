# Lab 6 – Inside the xv6 File System: notes

Environment: fresh upstream xv6-riscv (commit f780d78) on my Linux laptop, QEMU console driven by a script (real output). `mystat.c`, `find.c` and the `Makefile` (UPROGS has `_sleep _args _mystat _find`) are in this folder. Tests that need a clean disk were run after `rm fs.img; make fs.img`.

## Part 1 – Read what xv6 shows you

```
$ mkdir a
$ ls a
.              1 28 32
..             1 1 1024
```

**Observe**

1. `kernel/stat.h`: `T_DIR 1` = directory, `T_FILE 2` = regular file, `T_DEVICE 3` = device (console).
2. The root directory is inode 1 (`ROOTINO 1` in fs.h). Its `.` and `..` are both inode 1, because the root has no parent: `..` of the root points to itself.
3. A directory entry is a `struct dirent` of 16 bytes: a 2-byte inode number (`inum`) and a name of `DIRSIZ` = 14 bytes. 32 bytes = 2 entries: `.` (itself, inode 28 in my run) and `..` (the parent, inode 1).

## Part 2 – mystat

```
$ mystat README . console
README: file, inode 2, links 1, size 2441 bytes
.: directory, inode 1, links 2, size 1024 bytes
console: device, inode 27, links 1, size 0 bytes
$ ln README r2
$ mystat README r2
README: file, inode 2, links 2, size 2441 bytes
r2: file, inode 2, links 2, size 2441 bytes
$ rm README
$ mystat r2
r2: file, inode 2, links 1, size 2441 bytes
$ cat r2 | wc
48 336 2441
$ mystat nosuch
mystat: cannot stat nosuch
```
(The sheet shows `links 1` for `.` and inode 25 for `console`; mine are 2 and 27 because this disk already had the directory `a` made in Part 1, and the numbers depend on what was created before. Each subdirectory adds one link to its parent through its `..` entry.)

**Observe**

1. After `ln`, both names have the **same inode (2)** and `links` went from 1 to 2: a second name for the same file, with no copy. After `rm README` the inode and size are the same (inode 2, 2441 bytes, the data is untouched, `cat r2 | wc` still prints 48 336 2441) and only the link count went back to 1.
2. `sys_unlink` (kernel/sysfile.c, line 244) executes `ip->nlink--;` and writes the inode (`iupdate`), then `iunlockput(ip)` calls `iput`. In `iput` (kernel/fs.c about line 357-365) when `nlink == 0` and nobody has the file open (`ref == 1`), `itrunc(ip)` frees the data blocks and the inode is freed. So the blocks are freed only when the last name is gone and the last open file closes.
3. `struct dinode` has: `type`, `major`, `minor` (devices only), `nlink`, `size` and `addrs[NDIRECT+1]` (13 block numbers: 12 direct + 1 indirect). No owner, no group, no permission bits, no timestamps, and no field for a symbolic link.

## Part 3 – Measure the limits

```
kernel/fs.h:5:#define BSIZE   1024
kernel/fs.h:26:#define NDIRECT   12
kernel/fs.h:27:#define NINDIRECT (BSIZE / sizeof(uint))
kernel/fs.h:54:#define DIRSIZ 14
kernel/param.h:12:#define FSSIZE      2000
nmeta 47 (boot, super, log blocks 31, inode blocks 13, bitmap blocks 1) blocks 1953 total 2000
$ mkdir averyveryverylongname
$ ls
a              1 28 32
averyveryveryl 1 29 32
```

**Observe**

1. `ls` shows `averyveryveryl`: the name was cut to its first 14 characters, because `DIRSIZ` is 14, the length of the name field in a directory entry.
2. NINDIRECT = BSIZE / 4 = 1024 / 4 = 256 block numbers in the indirect block. Maximum = (12 + 256) blocks x 1024 bytes = 268 x 1024 = **274,432 bytes** (268 KiB).
3. `nmeta 47 ... total 2000`: the whole disk has **2000 blocks**: 1 boot + 1 superblock + **31 log** + **13 inode** + **1 bitmap** = 47 metadata blocks, and **1953 data blocks** are left.

## Part 4 – find

`find <dir> <name> [-n]` (in `find.c`) is based on `ls.c`: it opens the directory, reads the 16-byte `struct dirent` records, skips `inum == 0`, `.` and `..`, compares with `strcmp`, recurses into subdirectories (the directory fd is closed after the loop, and the buffer overflow check is done before copying) and with `-n` also prints the inode number.

Test on a fresh disk (exact sequence of the sheet):
```
$ mkdir a
$ mkdir a/b
$ echo x > a/b/r2
$ echo y > a/r2
$ ln cat r2
$ find . r2
./a/b/r2
./a/r2
./r2
$ find a b
a/b
$ find . r2 -n
./a/b/r2 (inode 30)
./a/r2 (inode 31)
./r2 (inode 3)
$ mystat cat r2
cat: file, inode 3, links 2, size 37320 bytes
r2: file, inode 3, links 2, size 37320 bytes
```

Stretch: only `./r2` (inode 3) is the same file as `cat` (inode 3, and `mystat` shows 2 links for both names). The other two `r2` files are different files (inodes 30 and 31) that just share the name.
