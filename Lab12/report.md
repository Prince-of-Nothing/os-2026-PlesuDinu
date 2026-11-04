# Lab 12 – Producer, Consumer and the Other Tools

Environment: my own Linux laptop, gcc `-Wall -pthread`, no warnings. Files: `prodcons.c`, `condvar.c`, `readers.c`, `deadlock.c` (the **fixed** version, the one to hand in) and `deadlock_orig.c` (the version that hangs). When I run a hanging program through `timeout` with the output redirected, the C library keeps the lines in a buffer and they get lost when the program is killed, so for those runs I used `stdbuf -oL` (line-buffered output) to see the lines.

## Part 1 – Producer and consumer

```
$ ./prodcons
put 1    (in buffer: 1)
put 2    (in buffer: 2)
            take 1   (in buffer: 1)
put 3    (in buffer: 2)
put 4    (in buffer: 3)
put 5    (in buffer: 4)
            take 2   (in buffer: 3)
put 6    (in buffer: 4)
            take 3   (in buffer: 3)
put 7    (in buffer: 4)
            take 4   (in buffer: 3)
put 8    (in buffer: 4)
            take 5   (in buffer: 3)
            take 6   (in buffer: 2)
            take 7   (in buffer: 1)
            take 8   (in buffer: 0)
```
The same pattern as the expected output; in this run the consumer took item 1 a little earlier (after `put 2`), because the order of the two threads depends on timing. What never changes: "in buffer" never goes above 4.

**Observe**

1. `sem_wait(&empty)` stops it. `empty` starts at 4 (the free slots); after four `put`s it is 0, so the fifth `sem_wait(&empty)` blocks until the consumer calls `sem_post(&empty)` after a `take`.
2. At the start the **consumer** waits (it was created first): it blocks in `sem_wait(&full)`, because `full` starts at 0 (no filled slot). (After the first `put` it is woken up.)
3. With `pthread_mutex_lock(&lock)` before `sem_wait(&empty)`, the run printed only

```
put 1  (in buffer: 1)
put 2  (in buffer: 2)
put 3  (in buffer: 3)
put 4  (in buffer: 4)
exit code: 124   (killed by timeout after 6 s)
```
and then nothing: a **deadlock**. When the buffer is full, the producer already holds the mutex and sleeps in `sem_wait(&empty)`, waiting for a free slot. The consumer, to free a slot, must first lock the same mutex (to `take`), and the producer will not give it back until it gets a slot. Each one waits for the other. (The consumer never managed even one `take`, because the producer filled four slots before it got the lock.) The order must be: wait for the counting semaphore first, then lock the mutex.

## Part 2 – The condition variable

```
$ ./condvar
B: not ready, I sleep
A: message written
B: I read "hello"
```

**Observe**

1. The ordinary variable **`ready`** (protected by the mutex) remembers it. The condition variable `changed` stores nothing; it is only a place to sleep and be woken.
2. Yes, with `if (!ready)` it still works here and prints the same three lines: there is one writer, one reader, and only one signal, so the reader sleeps and wakes up exactly when `ready` is 1.
3. Because a wake-up does not guarantee that the condition is true now. Reasons: (a) *spurious wakeups* are allowed: `pthread_cond_wait` may return without anyone having signalled; (b) with several waiters, another thread can wake first, take the item/message and set the condition back, so when this thread gets the mutex again `ready` is 0 once more (and `pthread_cond_broadcast` wakes everybody, though only one can proceed). The `while` re-checks the condition after each wake-up.

## Part 3 – Readers and writers

```
$ ./readers    (the run in the figure: here the readers got the room before writer 1 and read 0)
reader 1 reads 0        (readers inside: 1)
reader 3 reads 0        (readers inside: 2)
reader 2 reads 0        (readers inside: 3)
writer 1 writes 10 (alone)
writer 2 writes 20 (alone)
```

The threads do not start in a fixed order, as the sheet warns. In a loop of 60 runs on my machine (counted without looking at the screen) writer 1 went first 36 times, and in the other 24 runs a reader got the room before writer 1 and read the old value 0. What never changed: a writer was always alone in the room, and the readers could be inside together.

**Observe**

1. `if (++readers == 1) sem_wait(&room);` and `if (--readers == 0) sem_post(&room);`. The first reader locks the room and the others do not touch `room` again, so all readers can be inside together. A writer needs `room` (`sem_wait(&room)`), so it can enter only when no reader is inside (the last one out has posted it), and while the writer is in, the first reader blocks on `room`.
2. `readers` is a shared variable that every reader increments and decrements: `++readers` and `--readers` are the same read-modify-write race as `counter++` in Lab 11. Without `rlock`, two readers arriving together could both load the same old value, so one increment or decrement is lost and `readers` no longer says how many readers are inside. If the count is too high, the last reader out never sees 0, `room` is never posted and the writers wait forever; if it is too low, `room` is posted while a reader is still inside and a writer can enter and write while that reader is reading. (The first reader to arrive could also be counted twice or not at all, so the room could be taken twice or not taken.)
3. Writer 2 would starve: as long as there is always at least one reader inside, `readers` never drops to 0, the room is never released, and writer 2 waits forever (starvation).

## Part 4 – Build a deadlock, then remove it

Original (`deadlock_orig.c`):
```
$ timeout 5 stdbuf -oL ./deadlock_orig ; echo "exit code: $?"
one: I have A, I want B
two: I have B, I want A
exit code: 124
```
Fixed (`deadlock.c`, `two()` locks A first, then B, the same order as `one()`; the text of its first `printf` still says "I have B", as in the sheet, only the order of the locks changed):
```
$ timeout 5 ./deadlock; echo "exit code: $?"
one: I have A, I want B
one: I have both
two: I have B, I want A
two: I have both
done
exit code: 0
```

**Observe**

1. In the stuck run, `one` holds **A** and waits for **B**; `two` holds **B** and waits for **A**. The circle: `one` → (wants B) → `two` → (wants A) → `one`. Nobody can proceed, and nobody will release anything.
2. Without the two `sleep(1)` lines the original still hangs in more than half of the runs: in 10 consecutive runs (the last figure of this part) it hung (exit code 124) **6 times** and finished 4 times (`0 124 0 124 0 124 0 124 124 124`). It is worse because the bug becomes a timing accident: whether it deadlocks depends on whether one thread finishes both locks before the other starts, so it can pass every test on a quiet machine and hang on a customer's server, and it is very hard to reproduce and debug.
3. If every thread takes the locks in the same global order (A then B), a thread that holds B has already got A, so nobody can be holding one lock while waiting for another that is held by a thread waiting for the first one: a circle of waiting cannot form.
