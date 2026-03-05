#include "types.h"
#include "x86.h"
#include "defs.h"
#include "date.h"
#include "param.h"
#include "memlayout.h"
#include "mmu.h"
#include "proc.h"
#include "spinlock.h"

extern struct {
  struct spinlock lock;
  struct proc proc[NPROC];
} ptable;

int
sys_fork(void)
{
  return fork();
}

int
sys_exit(void)
{
  exit();
  return 0;  // not reached
}

int
sys_wait(void)
{
  return wait();
}

int
sys_kill(void)
{
  int pid;

  if(argint(0, &pid) < 0)
    return -1;
  return kill(pid);
}

int
sys_getpid(void)
{
  return myproc()->pid;
}

int
sys_sbrk(void)
{
  int addr;
  int n;

  if(argint(0, &n) < 0)
    return -1;
  addr = myproc()->sz;
  if(growproc(n) < 0)
    return -1;
  return addr;
}

int
sys_sleep(void)
{
  int n;
  uint ticks0;

  if(argint(0, &n) < 0)
    return -1;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(myproc()->killed){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

// return how many clock tick interrupts have occurred
// since start.
int
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

/*
 * 2024 OS 설계과제2
 * MLFQ 방식으로 구현한 scheduler를 위한 시스템 콜 함수
 * 스케줄링 테스트를 위해 프로세스의 초기
 * q_level, cpu_burst, cpu_wait, io_wait_time, end_time 값을 설정하는 함수.
 */
int
sys_set_proc_info(void)
{
	int q_level = 0;
	int cpu_burst = 0;
	int cpu_wait = 0;
	int io_wait_time = 0;
	int end_time = -1;

	struct proc *curproc = myproc();		// 현재 실행 중인 프로세스의 정보를 가져옴.

	if( argint(0, &q_level) < 0 ||			// 설정할 초기 세팅 값을 사용자로부터 매개변수로 받음.
	    argint(1, &cpu_burst) < 0 ||
	    argint(2, &cpu_wait) < 0 ||
	    argint(3, &io_wait_time) < 0 ||
		  argint(4, &end_time) < -1 ) {
		
		return -1;
	}

	acquire(&ptable.lock);
	// 매개변수로 받은 초기 세팅 값으로 프로세스의 멤버 변수 값 초기화
	curproc->q_level = q_level;
	curproc->cpu_burst = cpu_burst;
	curproc->cpu_wait = cpu_wait;
	curproc->io_wait_time = io_wait_time;
  curproc->end_time = end_time;

  #ifdef DEBUG
    	if(curproc && curproc->pid > 3)
      		cprintf("Set process %d's info complete\n", curproc->pid);
  	#endif
  
	release(&ptable.lock);

	return 0;
}
