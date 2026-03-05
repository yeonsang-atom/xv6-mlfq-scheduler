#include "types.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "mmu.h"
#include "x86.h"
#include "traps.h"
#include "spinlock.h"
#include "proc.h"

// Interrupt descriptor table (shared by all CPUs).
struct gatedesc idt[256];
extern uint vectors[];  // in vectors.S: array of 256 entry pointers
struct spinlock tickslock;
uint ticks;

extern struct {
  struct spinlock lock;
  struct proc proc[NPROC];
} ptable;

void
tvinit(void)
{
  int i;

  for(i = 0; i < 256; i++)
    SETGATE(idt[i], 0, SEG_KCODE<<3, vectors[i], 0);
  SETGATE(idt[T_SYSCALL], 1, SEG_KCODE<<3, vectors[T_SYSCALL], DPL_USER);

  initlock(&tickslock, "time");
}

void
idtinit(void)
{
  lidt(idt, sizeof(idt));
}

//PAGEBREAK: 41
// CPU가 시스템 호출, 인터럽트 등의 예외를 처리할 때 호출되는 함수이다.
// 직접 호출되지 않고, CPU가 예외 상황을 감지하면 하드웨어와 커널에 의해 자동으로 호출.
void
trap(struct trapframe *tf)
{ 
  // 시스템 호출이 발생한 경우.
  // syscall() 함수를 호출하여 시스템 호출을 처리.
  if(tf->trapno == T_SYSCALL){
    if(myproc()->killed)
      exit();
    myproc()->tf = tf;
    syscall();
    if(myproc()->killed)
      exit();
    return;
  }

  switch(tf->trapno){
  case T_IRQ0 + IRQ_TIMER:    // 타이머 인터럽트
    if(cpuid() == 0){
      acquire(&tickslock);;
      ticks++;                // 타이머 인터럽트 발생할 때마다 ticks 증가

      struct proc *p;
      acquire(&ptable.lock);
      // 타이머 인터럽트가 발생할 때마다 프로세스 테이블을 순회하며 각 프로세스의 상태에 따라서
      // 멤버 변수의 값을 증가시킨다. 여기서 증가시키는 각 멤버 변수들로 yield(), aging(), 프로세스 종료 등
      // 다양한 작업을 위한 프로세스의 멤버 변수들을 업데이트 할 수 있다.
      for(p = ptable.proc; p < &ptable.proc[NPROC]; p++) {
        if (p && p->state == RUNNING) {         // 실행 중인 경우 cpu_burst 증가
          p->cpu_burst++;
		    }
        else if(p && p->state == RUNNABLE) {    // 실행 대기 중인 경우 cpu_wait 증가
          // cpu_wait >= 250인 경우, 해당 프로세스 aging 수행
          if(p->cpu_wait >= 250 && p->cpu_usage < p->end_time) {
            aging(p);
          }
          p->cpu_wait++;
        }
        else if(p && p->state == SLEEPING) {    // I/O 작업이나 특정 이벤트 대기 중인 경우 io_wait_time 증가
          p->io_wait_time++;
        }
      }
      release(&ptable.lock);
      wakeup(&ticks);
      release(&tickslock);
    }
    lapiceoi();
    break;
  case T_IRQ0 + IRQ_IDE:
    ideintr();
    lapiceoi();
    break;
  case T_IRQ0 + IRQ_IDE+1:
    // Bochs generates spurious IDE1 interrupts.
    break;
  case T_IRQ0 + IRQ_KBD:    // 키보드 입력
    kbdintr();
    lapiceoi();
    break;
  case T_IRQ0 + IRQ_COM1:
    uartintr();
    lapiceoi();
    break;
  case T_IRQ0 + 7:
  case T_IRQ0 + IRQ_SPURIOUS:
    cprintf("cpu%d: spurious interrupt at %x:%x\n",
            cpuid(), tf->cs, tf->eip);
    lapiceoi();
    break;

  //PAGEBREAK: 13
  default:
    if(myproc() == 0 || (tf->cs&3) == 0){
      // In kernel, it must be our mistake.
      cprintf("unexpected trap %d from cpu %d eip %x (cr2=0x%x)\n",
              tf->trapno, cpuid(), tf->eip, rcr2());
      panic("trap");
    }
    // In user space, assume process misbehaved.
    cprintf("pid %d %s: trap %d err %d on cpu %d "
            "eip 0x%x addr 0x%x--kill proc\n",
            myproc()->pid, myproc()->name, tf->trapno,
            tf->err, cpuid(), tf->eip, rcr2());
    myproc()->killed = 1;
  }

  // Force process exit if it has been killed and is in user space.
  // (If it is still executing in the kernel, let it keep running
  // until it gets to the regular system call return.)
  if(myproc() && myproc()->killed && (tf->cs&3) == DPL_USER){
    exit();
  }
  // Force process to give up CPU on clock tick.
  // If interrupts were on while locks held, would need to check nlock.
  // 타이머 인터럽트가 발생한 경우 명세에서 주어진 조건대로 yield()가 호출되는 조건문 작성.
  // 1. 실행 중인 프로세스가 속한 큐 레벨의 time slice만큼 CPU를 사용한 경우
  // 2. 프로세스의 총 cpu 사용시간이 응용 프로그램의 총 cpu 할당량 (종료 시간)에 도달한 경우
  if(myproc() && myproc()->state == RUNNING && tf->trapno == T_IRQ0+IRQ_TIMER) {
    if(myproc()->end_time > 0 && (myproc()->end_time <= (myproc()->cpu_usage + myproc()->cpu_burst)
      || myproc()->cpu_burst >= time_quantum(myproc()->q_level))){
      if(myproc()->cpu_usage + myproc()->cpu_burst >= myproc()->end_time) {
        myproc()->killed = 1;
      }
      yield();
    }
  }

  // Check if the process has been killed since we yielded
  if(myproc() && myproc()->killed && (tf->cs&3) == DPL_USER) {
    exit();
  }
}
