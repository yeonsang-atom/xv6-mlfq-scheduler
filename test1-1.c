#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"

int main(void) {
    printf(1, "start scheduler_test\n");    // 스케줄러 테스트 시작 메세지 출력

    int pid;

    // fork() 함수를 통해 PID 4인 자식 프로세스 생성
    if((pid = fork()) < 0) {        // fork() 에러 처리
        printf(1, "fork error\n");
        exit();
    }
    else if (pid == 0) {            // 생성된 자식 프로세스에 set_proc_info() 시스템 호출을 통해 초기 멤버 변수 값 설정.
        set_proc_info(0, 0, 0, 0, 500);
        while(1) { }                // 해당 프로세스가 cpu 사용을 end_time에 도달하여 종료될 때까지 무한 루프를 통해 대기
    }
    else {                          // 부모 프로세스는 자식 프로세스 종료까지 대기 후 자식 프로세스가 종료되면 종료 메세지 출력
        wait();
        printf(1, "end of scheduler_test\n");
    }
    exit();
}
