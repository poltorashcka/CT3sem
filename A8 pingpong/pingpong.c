//A8 pipngpong N
#include <stdio.h>
#include <time.h>
#include <sys/wait.h>
#include <unistd.h>
#include <sys/resource.h>
#include <stdlib.h>
#include <string.h>

void snd(int fd, int* token);
void rcv(int fd, int* token);
void pr(char c, int token);

int main(int ac, char* av[]) {
    struct timespec tp1, tp2;
    struct rusage ru;

    int N = atoi(av[1]);
    int token = 13;
    int rcnt = 0;

    //start pipe
    int fds1[2] = {0, 0};
    int fds2[2] = {0, 0};
    int p1 = pipe(fds1);
    int p2 = pipe(fds2);
    if ((p1 < 0) || (p2 < 0)) {
        perror("pipe fail");
        exit(1);
    }

    int f = fork();
    //child
    if (f == 0) {
        close(fds1[1]);
        close(fds2[0]);
        for (int i = 0; i < N; i++) {
            rcv(fds1[0], &token);
            //pr('d', token);
            token++;
            snd(fds2[1], &token);
            //pr('c', token);
        }
        close(fds1[0]);
        close(fds2[1]);

        printf("child final token = %d\n", token);

        _exit(0);
    }   

    //parent
    close(fds1[0]);
    close(fds2[1]);
    clock_gettime(CLOCK_MONOTONIC, &tp1);
    for (int i = 0; i < N; i++) {
        snd(fds1[1], &token);
        //pr('p', token);
        rcv(fds2[0], &token);
        rcnt++;
        //pr('q', token);
    }
    clock_gettime(CLOCK_MONOTONIC, &tp2);
    getrusage(RUSAGE_SELF, &ru);
    close(fds1[1]);
    close(fds2[0]);
    wait(NULL);

    printf("parent final token = %d\n", token);
    printf("number of rounds: %d\n", rcnt);
    printf("my avg round time: %.3fms\n", (tp2.tv_sec - tp1.tv_sec) * (1e3 * N) + (tp2.tv_nsec - tp1.tv_nsec) / (1e6 * N));
    printf("sys avg round time: %.3fms\n", (float)(ru.ru_stime.tv_sec * 1e6 + ru.ru_stime.tv_usec) / (1e3 * N));
    printf("user avg round time: %.3fms\n", (float)(ru.ru_utime.tv_sec * 1e6 + ru.ru_utime.tv_usec) / (1e3 * N));

    return 0;
}

void snd(int fd, int* token) {
    write(fd, token, 4);
}

void rcv(int fd, int* token) {
    read(fd, token, 4);
}

void pr(char c, int token) {
    char s[50] = {0};
    if (c == 'p') {
        sprintf(s, "parent sent token = %d\n", token);
        write(1, s, strlen(s));
    } else if (c == 'q') {
        sprintf(s, "parent recieved token = %d\n", token);
        write(1, s, strlen(s));
    } else if (c == 'c') {
        sprintf(s, "child sent token = %d\n", token);
        write(1, s, strlen(s));
    } else if (c == 'd') {
        sprintf(s, "child recieved token = %d\n", token);
        write(1, s, strlen(s));
    }
}