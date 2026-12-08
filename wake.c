#include "jarvis.h"
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>
#include <sys/stat.h>

void wake_fifo_drain(void)
{
    int fd = open(WAKE_FIFO, O_RDWR | O_NONBLOCK);
    if (fd < 0)
        return;
    char junk[256];
    while (read(fd, junk, sizeof(junk)) > 0) {
    }
    close(fd);
}

int wait_lowwi_wake(void)
{
    if (mkfifo(WAKE_FIFO, 0666) != 0 && errno != EEXIST)
        return -1;

    wake_fifo_drain();

    printf("[wake — waiting on Lowwi daemon]\n");
    fflush(stdout);

    int fd = open(WAKE_FIFO, O_RDWR);
    if (fd < 0) {
        perror("open wake fifo");
        return -1;
    }

    char buf[256];
    for (;;) {
        ssize_t n = read(fd, buf, sizeof(buf) - 1);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            close(fd);
            return -1;
        }
        if (n == 0)
            continue;
        buf[n] = '\0';
        if (strncmp(buf, "WAKE", 4) == 0) {
            printf("%s", buf);
            fflush(stdout);
            close(fd);
            return 0;
        }
    }
}
