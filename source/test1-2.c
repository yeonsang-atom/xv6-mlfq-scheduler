#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"

int main(void) {
    printf(1, "start scheduler_test\n");        // 스케줄러 테스트 시작 메세지 출력

    int pid;

    // test1-1.c와 동일하게 fork() 함수를 통해 자식 프로세스 생
    if((pid = fork()) < 0) {            // fork 에러 처리
        printf(1, "fork error\n");
        exit();
    }
    else if (pid == 0) {                // 자식 프로세스인 경우 set_proc_info() 시스템 호출을 통해 멤버 변수 초기 값 설정
        set_proc_info(1, 0, 0, 0, 500);
        while(1) { }                    // 해당 프로세스 스케줄러 테스트가 종료될 때까지 무한 루프를 통해 대기
    }
    else {                              // 부모 프로세스는 자식 프로세스가 끝날 때까지 대기 후,
        wait();                         // 자식 프로세스가 종료되면 테스트 종료 메시지 출력 후 종료.
        printf(1, "end of scheduler_test\n");
    }
    exit();
}
