
// Per-CPU state
struct cpu {
  uchar apicid;                // Local APIC ID
  struct context *scheduler;   // swtch() here to enter scheduler
  struct taskstate ts;         // Used by x86 to find stack for interrupt
  struct segdesc gdt[NSEGS];   // x86 global descriptor table
  volatile uint started;       // Has the CPU started?
  int ncli;                    // Depth of pushcli nesting.
  int intena;                  // Were interrupts enabled before pushcli?
  struct proc *proc;           // The process running on this cpu or null
};


extern struct cpu cpus[NCPU];
extern int ncpu;

//PAGEBREAK: 17
// Saved registers for kernel context switches.
// Don't need to save all the segment registers (%cs, etc),
// because they are constant across kernel contexts.
// Don't need to save %eax, %ecx, %edx, because the
// x86 convention is that the caller has saved them.
// Contexts are stored at the bottom of the stack they
// describe; the stack pointer is the address of the context.
// The layout of the context matches the layout of the stack in swtch.S
// at the "Switch stacks" comment. Switch doesn't save eip explicitly,
// but it is on the stack and allocproc() manipulates it.
struct context {
  uint edi;
  uint esi;
  uint ebx;
  uint ebp;
  uint eip;
};

enum procstate { UNUSED, EMBRYO, SLEEPING, RUNNABLE, RUNNING, ZOMBIE };

// Per-process state
struct proc {
  uint sz;                     // Size of process memory (bytes)
  pde_t* pgdir;                // Page table
  char *kstack;                // Bottom of kernel stack for this process
  enum procstate state;        // Process state
  int pid;                     // Process ID
  struct proc *parent;         // Parent process
  struct trapframe *tf;        // Trap frame for current syscall
  struct context *context;     // swtch() here to run process
  void *chan;                  // If non-zero, sleeping on chan
  int killed;                  // If non-zero, have been killed
  struct file *ofile[NOFILE];  // Open files
  struct inode *cwd;           // Current directory
  char name[16];               // Process name (debugging)

  /* 
   * 2024 OS 설계과제2를 위한 strcut proc 내부에
   * 6가지 멤버 변수 추가
   */
  int q_level;                  // 프로세스가 속해 있는 큐의 레벨
  int cpu_burst;                // Time Quantum 내에서의 cpu 사용 시간
  int cpu_wait;                 // RUNNABLE 상태 후, 해당 레벨 큐에서 대기한 시간
  int io_wait_time;             // 해당 큐에서 SLEEPING 상태 시간
  int end_time;                 // 응용 프로그램의 cpu 총 사용 할당량
  int cpu_usage;                // 응용 프로그램의 특정 시점에서의 cpu 총 사용 시간
};

// Process memory is laid out contiguously, low addresses first:
//   text
//   original data and bss
//   fixed-size stack
//   expandable heap


// 4-level queue 각각의 time quantum
#define TIME_QUANTUM_0 10
#define TIME_QUANTUM_1 20
#define TIME_QUANTUM_2 40
#define TIME_QUANTUM_3 80

/* 2024 OS 설계 과제2를 위한 함수
 * proc.c에서 상세 설
 */
int time_quantum(int q_level);
void move_to_lower_queue(struct proc *p);
void aging(struct proc *p);