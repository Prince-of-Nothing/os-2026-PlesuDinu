#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

// pause() ends up in sys_pause(), which calls backtrace() (Lab 14).
int
main(int argc, char *argv[])
{
  pause(1);
  exit(0);
}
