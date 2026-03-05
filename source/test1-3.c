#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"

int main(void) {
    printf(1, "start scheduler_test\n");

    int num_processes = 3;          // 생성할 자식 프로세스의 수.
    int pids[num_processes];        // 생성된 자식 프로세스의 pid 값을 저장할 정수형 배열 선언

    // 반복문을 통해 3개의 자식 프로세스를 생성하고 생성 시, 생기는 에러 처리
    // 앞선 1, 2 테스트와 유사하게 자식 프로세스의 경우 set_proc_info() 시스템 호출을 통해
    // 테스트를 위한 멤버 변수를 세팅하고 end_time에 도달하여 종료될 때까지 무한 루프로 대기
    for (int i = 0; i < num_processes; i++) {
        if ((pids[i] = fork()) < 0) {
            printf(1, "fork error\n");
            exit();
        }
        else if (pids[i] == 0) {
            // 자식 프로세스: 각 프로세스가 설정을 적용하고 무한 루프에 진입
            set_proc_info(2, 0, 0, 0, 300);  // 각 자식 프로세스에 서로 다른 end_time 설정
            while (1) { }  // 무한 루프로 end_time 도달 대기
        }
    }

    // 부모 프로세스는 모든 자식이 종료될 때까지 대기
    for (int i = 0; i < num_processes; i++) {
        wait();
    }

    // 스케줄러 테스트 종료
    printf(1, "end of scheduler_test\n");
    for(int i = 0; i < num_processes; i++) {
        exit();
    }
}
