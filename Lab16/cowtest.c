#include "kernel/types.h"
#include "kernel/memlayout.h"
#include "user/user.h"

// 1. allocate two thirds of physical memory, then fork: a kernel that copies
//    every page on fork runs out of memory here.
void
simple()
{
  int sz = ((PHYSTOP - KERNBASE) / 3) * 2;
  printf("simple: ");
  char *p = sbrk(sz);
  for(char *q = p; q < p + sz; q += 4096)
    *(int*)q = getpid();
  int pid = fork();
  if(pid < 0){
    printf("fork failed\n");
    exit(1);
  }
  if(pid == 0)
    exit(0);
  wait(0);
  sbrk(-sz);
  printf("ok\n");
}

// 2. the child writes to a shared page: the parent must not see it.
void
isolation()
{
  char *p = sbrk(4096);
  p[0] = 'P';
  printf("isolation: ");
  int pid = fork();
  if(pid == 0){
    p[0] = 'C';              // write fault: the child gets its own copy
    exit(p[0] == 'C' ? 0 : 1);
  }
  int st;
  wait(&st);
  if(st != 0 || p[0] != 'P'){
    printf("FAILED, parent sees '%c'\n", p[0]);
    exit(1);
  }
  printf("ok\n");
}

// 3. the kernel writes into a shared page (read() into a buffer that is
//    still shared with the parent): copyout() must copy it first.
void
file()
{
  static char buf[4096];
  int fds[2];
  printf("file: ");
  buf[0] = 99;
  pipe(fds);
  int pid = fork();
  if(pid == 0){
    int j = 0;
    read(fds[0], buf, sizeof(j));   // the kernel writes into the child's copy
    exit(*(int*)buf == 7 ? 0 : 1);
  }
  int v = 7;
  write(fds[1], &v, sizeof(v));
  int st;
  wait(&st);
  if(st != 0 || buf[0] != 99){
    printf("FAILED\n");
    exit(1);
  }
  printf("ok\n");
}

int
main(void)
{
  simple();
  simple();      // the first one must have given all its memory back
  isolation();
  file();
  printf("ALL COW TESTS PASSED\n");
  exit(0);
}
