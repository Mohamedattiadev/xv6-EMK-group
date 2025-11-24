#include "types.h"
#include "stat.h"
#include "user.h"

// =============================================================
// Ticket lock implementation
// =============================================================

// atomic fetch_and_add using x86's xaddl
static inline uint
fetch_and_add(volatile uint *var, uint value)
{
  asm volatile("lock; xaddl %0, %1"
               : "+r"(value), "+m"(*var)
               :
               : "memory");
  return value;
}

void
lock_init(lock_t *lock)
{
  lock->ticket = 0;
  lock->turn   = 0;
}

void
lock_acquire(lock_t *lock)
{
  uint my = fetch_and_add(&lock->ticket, 1);
  while(lock->turn != my)
    ;
}

void
lock_release(lock_t *lock)
{
  lock->turn++;
}

// =============================================================
// User-level threads built on clone() / join()
// =============================================================

int
thread_create(void (*start_routine)(void*, void*), void *arg1, void *arg2)
{
  void *stack;
  int pid;

  // allocate 2 pages so that we can safely align to a page
  stack = malloc(PGSIZE * 2);
  if(stack == 0)
    return -1;

  // align up to next page boundary
  uint p = (uint)stack;
  if(p % PGSIZE)
    p += (PGSIZE - (p % PGSIZE));

  stack = (void*)p;

  pid = clone(start_routine, arg1, arg2, stack);
  if(pid < 0){
    // we could free(stack) here, but malloc/free in xv6 is primitive.
    return -1;
  }

  return pid;
}

int
thread_join(void)
{
  void *stack;
  int pid = join(&stack);

  if(pid < 0)
    return -1;

  // DO NOT free(stack) here because we don't have the original malloc ptr.
  // All user memory is freed when the process exits anyway.
  return pid;
}

