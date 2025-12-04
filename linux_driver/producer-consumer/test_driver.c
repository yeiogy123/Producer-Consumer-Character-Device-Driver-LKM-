// test_driver.c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <string.h>

#define DEVICE "/dev/producer_consumer"

void writer(int id) {
    int fd = open(DEVICE, O_WRONLY);
    if (fd < 0) { perror("open"); exit(1); }

    char msg[10];
    for (int i = 0; i < 10; i++) {
        snprintf(msg, sizeof(msg), "%d", id);
        if (write(fd, msg, 1) < 0) perror("write");
        else{
            printf("Writer %d (pid=%d) wrote char='%s'\n", id, getpid(), msg);
        }
        usleep(100000); // 0.1s
    }
    close(fd);
}

void reader(int id) {
    int fd = open(DEVICE, O_RDONLY);
    if (fd < 0) { perror("open"); exit(1); }

    char c;
    for (int i = 0; i < 10; i++) {
        if (read(fd, &c, 1) < 0) perror("read");
        else{
            printf("Reader %d (pid=%d) got char='%c'\n", id, getpid(), c);
        }
        usleep(150000); // 0.15s
    }
    close(fd);
}

int main() {
    pid_t pids[128];
    // 2 writers
    for (int i = 0; i < 8; i++) {
        if ((pids[i] = fork()) == 0) { writer(i+1); exit(0); }
    }
    // 2 readers
    for (int i = 0; i < 8; i++) {
        if ((pids[i+5] = fork()) == 0) { reader(i+1); exit(0); }
    }

    // wait all child processes
    for (int i = 0; i < 16; i++) waitpid(pids[i], NULL, 0);

    return 0;
}
