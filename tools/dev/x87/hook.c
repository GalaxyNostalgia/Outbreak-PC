#include <stdio.h>
#include <stdint.h>
#include <string.h>
#define N __attribute__((no_instrument_function))
static void *last; static int busy; static struct { void *f,*c; int n; } seen[400]; static int ns;
N static int depth(void){ struct { uint32_t c,s,t,r[4]; } e; __asm__ volatile("fnstenv %0\n\tfldenv %0":"=m"(e)); return (e.t&0xFFFF)!=0xFFFF; }
extern int main(int, char **);
#include <sys/syscall.h>
#include <unistd.h>
void N __cyg_profile_func_enter(void *f, void *c){
  if (depth() && syscall(SYS_gettid)==getpid()) { int i; __asm__ volatile("fninit");
    for(i=0;i<ns;i++) if(seen[i].f==last) break; if(i==ns&&ns<400){ seen[ns++].f=last; char b[200]; int k=snprintf(b,200,"[x87left] after %p, found entering %p from %p\n",last,f,c); if(write(2,b,k)){} } }
}
void N __cyg_profile_func_exit(void *f, void *c){ last=f; }
