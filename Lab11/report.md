# Lab 11 – The Race and the Semaphore

Environment: my own Linux laptop (12 logical CPUs), gcc `-Wall -pthread`, **no -O2**. The five required programs (`race.c`, `mutex.c`, `sem.c`, `order.c`, `parking.c`) and the optional `atomic.c` are in this folder; they compile without warnings. Timings are from `time` in bash; they are machine specific, only the order matters.

## Part 1 – See the race

```
$ ./race        (five runs)
counter = 1027848 (expected 2000000)
counter = 1086716 (expected 2000000)
counter = 1126674 (expected 2000000)
counter = 1040391 (expected 2000000)
counter = 1270671 (expected 2000000)
```

**Observe**

1. `counter++` is three steps: (1) **load** the value of `counter` from memory into a register, (2) **add** 1 to the register, (3) **store** the register back into memory.
2. Thread A loads 100 into its register. Before A stores, the scheduler lets thread B run on another core: B also loads 100, adds 1 and stores 101. Then A adds 1 to its old 100 and stores 101 as well. Two additions were made, but the counter went up by only one: one addition is lost. (With a million additions per thread this happens hundreds of thousands of times, so we end at about 1.0 to 1.3 million.)
3. Because the interleaving of the two threads depends on the timing (which core, when the OS interrupts, cache effects), which is different in every run, so the number of lost updates is different too.

## Part 2 – Fix it: mutex, then semaphore

```
$ ./mutex   (3 runs)    counter = 2000000 (expected 2000000)  every time
$ ./sem     (3 runs)    counter = 2000000 (expected 2000000)  every time
```

`time` (real time of one run each):

| program | real time | result |
|---|---|---|
| race | 0.004 s | wrong |
| mutex | 0.097 s | 2000000 |
| sem | 0.112 s | 2000000 |
| atomic (optional) | 0.023 s | 2000000 |

The order is the same as on the reference machine (race < mutex < sem). The values are one run each (Figure 2.2); the absolute times depend on how busy the machine is, so only the order and the ratios matter: the lock costs about 25 times the unprotected race, and the semaphore a little more than the mutex.

**Observe**

1. Yes, both gave exactly 2 000 000 in all 3 runs (and in the repeated runs I made for the timing).
2. With `sem_init(&s, 0, 2)` two threads can be inside the critical section at the same time (the value 2 lets two `sem_wait` calls succeed), so it is no longer a lock and the race is back. Five runs gave 1797683, 1550751, 1776016, 1532287 and 1825722: always below 2 000 000, i.e. lost updates. (The results are closer to 2 000 000 than in Part 1 because the semaphore still makes the threads wait for each other some of the time, but any value below 2 000 000 means lost updates, and the number is different on every run.)
3. Every `lock`/`unlock` (or `sem_wait`/`sem_post`) is extra work, and, worse, when one thread holds the lock the other one must wait (and may be put to sleep by the kernel and woken up again), so the two threads cannot really work in parallel inside the critical section. `race` has none of this, but it is wrong.

## Part 3 – A semaphore as a signal

```
$ ./order
B: waiting for the message...
A: message written          (after one second)
B: I read "hello"
```

**Observe**

1. With `sem_init(&ready, 0, 1)`:
```
B: waiting for the message...
B: I read ""
A: message written
```
B reads an **empty** message: the semaphore is already 1, so `sem_wait` succeeds at once and does not block. B reads `message` before A has written it (it is still empty), and A writes later.
2. A semaphore that starts at 0 means "nothing is available yet": it is a closed door / a signal that waits to be given. Whoever calls `sem_wait` blocks until another thread calls `sem_post`.

## Part 4 – A semaphore as a counter: the parking lot

```
$ ./parking
car 3 enters (inside: 1)
car 4 enters (inside: 2)
car 6 enters (inside: 3)
car 4 leaves (inside: 2)
car 3 leaves (inside: 1)
car 6 leaves (inside: 0)
car 5 enters (inside: 1)
car 2 enters (inside: 2)
car 1 enters (inside: 3)
car 2 leaves (inside: 2)
car 5 leaves (inside: 1)
car 1 leaves (inside: 0)
```

**Observe**

1. The largest value of `inside` is **3**. The line `sem_wait(&places);` guarantees it: the semaphore starts at `PLACES` = 3, so only three cars can pass it, and a fourth car waits until some car calls `sem_post(&places)` when it leaves.
2. With `PLACES` = 1 the semaphore becomes a lock (a mutex, the same as in `sem.c`): only one car at a time, `inside` is never above 1, and the run takes 6 s (`real 6.002s`) because the cars go through one after the other (the output of my run: car 1 enters (inside: 1), car 1 leaves (inside: 0), car 2 enters ... one after the other).

## Optional – no lock at all (`atomic.c`)

`atomic_fetch_add` makes load+add+store one indivisible step. Result `counter = 2000000`, real time 0.023 s: slower than the unprotected race (it is a locked instruction that moves the cache line between the cores) but about four times faster than the mutex (0.097 s here).
