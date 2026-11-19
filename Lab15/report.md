# Lab 15 – Memory on Demand

Environment: my own Linux laptop (page size 4096 bytes, `vm.overcommit_memory = 0`). Files: `lazy.c` (the program of the sheet, compiles without warnings) and `lazy_half.c` (Part 2: `memset(big, 1, N / 2)`).

## Part 1 – Watch RSS

```
$ gcc -Wall -Wextra -o lazy lazy.c ; ./lazy
RSS before malloc:   1972 KiB
RSS after malloc:    2092 KiB (memory promised, not given)
RSS after touching: 264236 KiB (now really used)
```
(The same numbers on a second run.)

**Observe.** `malloc(256 MiB)` is too big for the normal heap, so the C library asks the kernel with `mmap`, and the kernel only *records* a new virtual region (a promise, a VMA); it does not give any physical page. That is why RSS grows by only 120 KiB (a few pages of bookkeeping, not the 256 MiB), not by 262144 KiB. The real memory comes later, **when the pages are touched**: the first write to each 4 KiB page of the region makes the CPU raise a page fault (the page has no entry in the page table); the kernel's fault handler finds a free physical frame, fills it with zeros, maps it into the process and restarts the instruction. `memset` touches all 65536 pages, so there are about 65536 page faults, and RSS jumps by 264236 - 2092 = 262144 KiB = exactly 256 MiB.

## Part 2 – Touch half

`lazy_half.c` touches only the first half (`memset(big, 1, N / 2)`):

```
RSS before malloc:   1972 KiB
RSS after malloc:    2092 KiB (memory promised, not given)
RSS after touching: 133164 KiB (now really used)
```

**Observe.** RSS is 133164 KiB, about **half (50.4%)** of the full value 264236 KiB: 133164 - 2092 = 131072 KiB = 128 MiB, exactly the half that was touched. Only the pages that the program really touched got a physical frame; the untouched half stays only a promise and costs no RAM at all.
