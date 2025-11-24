#include "types.h"
#include "stat.h"
#include "fcntl.h"
#include "user.h"
#include "x86.h"

char*
strcpy(char *s, const char *t)
{
  char *os;

  os = s;
  while((*s++ = *t++) != 0)
    ;
  return os;
}

int
strcmp(const char *p, const char *q)
{
  while(*p && *p == *q)
    p++, q++;
  return (uchar)*p - (uchar)*q;
}

uint
strlen(const char *s)
{
  int n;

  for(n = 0; s[n]; n++)
    ;
  return n;
}

void*
memset(void *dst, int c, uint n)
{
  stosb(dst, c, n);
  return dst;
}

char*
strchr(const char *s, char c)
{
  for(; *s; s++)
    if(*s == c)
      return (char*)s;
  return 0;
}

char*
gets(char *buf, int max)
{
  int i, cc;
  char c;

  for(i=0; i+1 < max; ){
    cc = read(0, &c, 1);
    if(cc < 1)
      break;
    buf[i++] = c;
    if(c == '\n' || c == '\r')
      break;
  }
  buf[i] = '\0';
  return buf;
}

int
stat(const char *n, struct stat *st)
{
  int fd;
  int r;

  fd = open(n, O_RDONLY);
  if(fd < 0)
    return -1;
  r = fstat(fd, st);
  close(fd);
  return r;
}

int
atoi(const char *s)
{
  int n;

  n = 0;
  while('0' <= *s && *s <= '9')
    n = n*10 + *s++ - '0';
  return n;
}

void*
memmove(void *vdst, const void *vsrc, int n)
{
  char *dst;
  const char *src;

  dst = vdst;
  src = vsrc;
  while(n-- > 0)
    *dst++ = *src++;
  return vdst;
}






// atomic fetch_and_add using x86's xaddl instruction
static inline uint
fetch_and_add(volatile uint *var, uint value)
{
  asm volatile("lock; xaddl %0, %1"
               : "+r"(value), "+m"(*var)
               :
               : "memory");
  return value;
}

// Initialize the lock
void
lock_init(lock_t *lock)
{
  lock->ticket = 0;
  lock->turn = 0;
}

// Acquire the lock (FIFO)
void
lock_acquire(lock_t *lock)
{
  uint my = fetch_and_add(&lock->ticket, 1); // take a ticket
  while(lock->turn != my)                   // wait for your turn
    ;
}

// Release the lock
void
lock_release(lock_t *lock)
{
  lock->turn++; // allow next ticket to enter
}


// Create a thread
int
thread_create(void (*start_routine)(void*, void*), void *arg1, void *arg2)
{
  void *stack;
  int pid;

  // allocate 2 pages to ensure we can align
  stack = malloc(PGSIZE * 2);
  if(stack == 0)
    return -1;

  // align stack to a 4096-byte boundary
  if((uint)stack % PGSIZE){
    stack = (void *) ((uint)stack + (PGSIZE - ((uint)stack % PGSIZE)));
  }

  pid = clone(start_routine, arg1, arg2, stack);
  if(pid < 0){
    // optional: free the memory (XV6 free sometimes unsafe)
    return -1;
  }

  return pid;
}

// Wait for any thread to finish
int
thread_join(void)
{
  void *stack;
  int pid = join(&stack);

  if(pid < 0)
    return -1;

  // If you trust XV6 free(), uncomment:
  // free(stack);

  return pid;
}
