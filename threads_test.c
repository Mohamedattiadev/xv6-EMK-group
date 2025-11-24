#include "types.h"
#include "stat.h"
#include "user.h"

#define PGSIZE 4096

volatile int counter = 0;

void
thread_func(void *arg1, void *arg2)
{
  int i;
  for(i = 0; i < 100000; i++){
    counter++;
  }
  exit();   // VERY IMPORTANT – threads must call exit()
}

int
main(int argc, char *argv[])
{
  printf(1, "Running threads_test...\n");

  void *stack1 = malloc(PGSIZE);
  void *stack2 = malloc(PGSIZE);

  int t1 = clone(thread_func, 0, 0, stack1);
  int t2 = clone(thread_func, 0, 0, stack2);

  void *s1, *s2;

  join(&s1);
  join(&s2);

  printf(1, "Final counter = %d (expected 200000)\n", counter);

  exit();
}

