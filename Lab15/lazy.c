/* lazy.c - the kernel gives you memory lazily: pages appear only when you touch them.
 * Each first touch is a page fault the kernel turns into a real page (demand paging).
 * Build: gcc -Wall -Wextra -o lazy lazy.c   Run: ./lazy
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

long rss_kb(void) {                       /* resident memory, from /proc */
    long size, resident;
    FILE *f = fopen("/proc/self/statm", "r");
    if (fscanf(f, "%ld %ld", &size, &resident) != 2) resident = 0;
    fclose(f);
    return resident * 4;                  /* pages -> KiB (4 KiB page) */
}

int main(void) {
    const size_t N = 256 * 1024 * 1024;   /* ask for 256 MiB */
    printf("RSS before malloc:   %ld KiB\n", rss_kb());
    char *big = malloc(N);
    printf("RSS after malloc:    %ld KiB (memory promised, not given)\n", rss_kb());
    memset(big, 1, N);                    /* touch every page: now they are real */
    printf("RSS after touching: %ld KiB (now really used)\n", rss_kb());
    free(big);
    return 0;
}
