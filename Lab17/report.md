# Lab 17 – Threads Share Memory, and Race

Environment: my own Linux laptop (12 logical CPUs), `gcc -Wall -Wextra -pthread`, no warnings. Files: `fire.c` (from the sheet), `fire4.c` (Part 2: four threads).

## Part 1 – Shared and racing

```
$ ./fire
thread 2 sees counter = 0
thread 1 sees counter = 0
expected: 2000000
counter: 1248624    (lost updates: the race)
$ ./fire
thread 1 sees counter = 0
thread 2 sees counter = 0
expected: 2000000
counter: 1034820    (lost updates: the race)
$ ./fire
thread 1 sees counter = 0
thread 2 sees counter = 0
expected: 2000000
counter: 1009794    (lost updates: the race)
$ ./fire
thread 1 sees counter = 0
thread 2 sees counter = 17765
expected: 2000000
counter: 1022512    (lost updates: the race)
```

In the last of these runs thread 2 printed `counter = 17765`, a value it never wrote: only thread 1 can have put it there. In the other three runs thread 2 printed `0`, because it started before thread 1 had added anything, so it depends on timing. To count how often it happens I ran `./fire` 300 times in a loop (without looking at the screen): in **200** of the 300 runs one of the threads printed a non-zero value at the start, for example `thread 1 sees counter = 72879`, `thread 2 sees counter = 57476` and `thread 2 sees counter = 402580`.

**Observe 1.** If thread 2 prints a non-zero value that it never wrote, it can only be the value thread 1 has written into `counter`: the two threads use the very same memory (same address space, same variable `counter`), and a change made by one is visible to the other at once, with no copying or message passing. (Two separate processes would each see 0.)

**Observe 2.** The final value is always below 2 000 000 and different on each run (1.01 to 1.25 million in my four runs) because `counter++` is not one step but three: load `counter` into a register, add 1, store the register back. When both threads run at the same time on different cores, both can load the same old value (say 100), both add 1 and both store 101: two additions, one increment, so one update is lost. How often the two threads overlap this way depends on exact timing (which core, interrupts, cache), which differs on each run, so the number of lost updates differs too.

## Part 2 – Make it worse, then think

```
$ ./fire4
thread 2 sees counter = 0
thread 3 sees counter = 0
thread 4 sees counter = 4921
thread 1 sees counter = 9570
expected: 4000000
counter: 1226512    (lost updates: 2773488)
$ ./fire4
thread 2 sees counter = 0
thread 3 sees counter = 0
thread 4 sees counter = 0
thread 1 sees counter = 0
expected: 4000000
counter: 1644879    (lost updates: 2355121)
$ ./fire4
thread 2 sees counter = 0
thread 3 sees counter = 0
thread 1 sees counter = 0
thread 4 sees counter = 0
expected: 4000000
counter: 1136315    (lost updates: 2863685)
```

Yes, the loss gets bigger: with two threads about 0.75 to 0.99 million updates were lost (about 37 - 50%), with four threads 2.4 to 2.9 million (about 59 - 72% of the work lost). More threads means more chances that two of them overlap on the same variable, and the result is even farther from the right one.

**Observe 3.** One idea stops the lost updates: make the read-add-write a **critical section that only one thread can be in at a time**, with a lock (a mutex, or a semaphore starting at 1), so that a thread finishes its load-add-store before another one may start its own. (Another way is a single atomic instruction for the addition.)
