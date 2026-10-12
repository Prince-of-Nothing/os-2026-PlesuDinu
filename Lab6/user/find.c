#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fs.h"
#include "user/user.h"

int shown_inode;   // set by the -n option: print the inode number too

// Return the last component of a path.
char *
basename(char *path)
{
  char *p;
  for(p = path + strlen(path); p >= path && *p != '/'; p--)
    ;
  return p + 1;
}

void
find(char *path, char *name)
{
  char buf[512], *p;
  int fd;
  struct dirent de;
  struct stat st;

  if((fd = open(path, 0)) < 0){
    fprintf(2, "find: cannot open %s\n", path);
    return;
  }
  if(fstat(fd, &st) < 0){
    fprintf(2, "find: cannot stat %s\n", path);
    close(fd);
    return;
  }

  if(st.type == T_FILE || st.type == T_DEVICE){
    close(fd);
    return;
  }

  // st is a directory
  if(strlen(path) + 1 + DIRSIZ + 1 > sizeof buf){
    fprintf(2, "find: path too long\n");
    close(fd);
    return;
  }
  strcpy(buf, path);
  p = buf + strlen(buf);
  *p++ = '/';
  while(read(fd, &de, sizeof(de)) == sizeof(de)){
    if(de.inum == 0)
      continue;
    if(strcmp(de.name, ".") == 0 || strcmp(de.name, "..") == 0)
      continue;
    memmove(p, de.name, DIRSIZ);
    p[DIRSIZ] = 0;
    if(strcmp(de.name, name) == 0){
      if(shown_inode)
        printf("%s (inode %d)\n", buf, de.inum);
      else
        printf("%s\n", buf);
    }
    if(stat(buf, &st) < 0){
      fprintf(2, "find: cannot stat %s\n", buf);
      continue;
    }
    if(st.type == T_DIR)
      find(buf, name);       // recurse; the directory fd is closed below
  }
  close(fd);
}

int
main(int argc, char *argv[])
{
  if(argc != 3 && !(argc == 4 && strcmp(argv[3], "-n") == 0)){
    fprintf(2, "usage: find <dir> <name> [-n]\n");
    exit(1);
  }
  shown_inode = (argc == 4);
  find(argv[1], argv[2]);
  exit(0);
}
