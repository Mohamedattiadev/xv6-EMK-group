#include "types.h"
#include "stat.h"
#include "user.h"
#include "pstat.h"

int main(void){
  struct pstat ps;
  settickets(30);                       // parent A: 30
  if(fork()==0){ settickets(20); while(1); }  // child B: 20 (busy)
  if(fork()==0){ settickets(10); while(1); }  // child C: 10 (busy)
  sleep(200);                           // let scheduler run them
  if(getpinfo(&ps)==0){
    printf(1,"PID   TICKETS  TICKS\n");
    for(int i=0;i<NPROC;i++)
      if(ps.inuse[i]) printf(1,"%d    %d        %d\n",
                              ps.pid[i], ps.tickets[i], ps.ticks[i]);
  }
  exit();
}
