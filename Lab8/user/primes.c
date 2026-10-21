#include "kernel/types.h"
#include "user/user.h"

// A pipeline of processes: each stage prints the first number it reads (a prime)
// and forwards only the numbers that are not divisible by it.
void
stage(int in) __attribute__((noreturn));

void
stage(int in)
{
  int p, n;
  if(read(in, &p, sizeof(p)) != sizeof(p)){   // no more numbers: end of the chain
    close(in);
    exit(0);
  }
  printf("prime %d\n", p);

  int fds[2];
  pipe(fds);
  if(fork() == 0){
    close(fds[1]);
    close(in);                                // the child does not need the old input
    stage(fds[0]);
  }
  close(fds[0]);
  while(read(in, &n, sizeof(n)) == sizeof(n))
    if(n % p != 0)
      write(fds[1], &n, sizeof(n));
  close(in);
  close(fds[1]);                              // lets the next stage see end-of-file
  wait(0);
  exit(0);
}

int
main(int argc, char *argv[])
{
  int fds[2];
  pipe(fds);
  if(fork() == 0){
    close(fds[1]);
    stage(fds[0]);
  }
  close(fds[0]);
  for(int n = 2; n <= 35; n++)
    write(fds[1], &n, sizeof(n));
  close(fds[1]);
  wait(0);
  exit(0);
}
