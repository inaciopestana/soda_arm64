#include <errno.h>
#include <stddef.h>
int shmget(int k, size_t s, int f) { errno = ENOSYS; return -1; }
