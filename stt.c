#include "jarvis.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

int listen_once(char *out, size_t outsz, int secs)
{
    out[0] = '\0';
    if (secs < 1) secs = 1;
    if (secs > 10) secs = 10;

    const char *tmpdir = getenv("TMPDIR");
    if (!tmpdir || !*tmpdir)
        tmpdir = "/data/data/com.termux/files/usr/tmp";

    char wav16[256], cmd[640];
    snprintf(wav16, sizeof(wav16), "%s/jarvis_16k.wav", tmpdir);
    unlink(wav16);
    unlink(WHISPER_RES);

    snprintf(cmd, sizeof(cmd),
             "rec -q -r 16000 -c 1 -e signed -b 16 '%s' "
             "silence 1 0.12 0.8%%  1 0.6 0.8%%  "
             "trim 0 %d 2>/dev/null",
             wav16, secs);

    if (system(cmd) != 0 || access(wav16, R_OK) != 0)
        return 0;

    {
        struct stat st;
        if (stat(wav16, &st) != 0 || st.st_size < 2000)
            return 0;
    }

    int fd = open(WHISPER_REQ, O_WRONLY);
    if (fd < 0) {
        perror("whisper request (is whisper_daemon running?)");
        unlink(wav16);
        return 0;
    }
    dprintf(fd, "%s\n", wav16);
    close(fd);

    for (int i = 0; i < 150; i++) {
        if (access(WHISPER_RES, R_OK) == 0)
            break;
        usleep(100000);
    }

    FILE *rf = fopen(WHISPER_RES, "r");
    if (!rf) {
        unlink(wav16);
        return 0;
    }
    if (!fgets(out, (int)outsz, rf)) {
        fclose(rf);
        unlink(wav16);
        return 0;
    }
    fclose(rf);
    unlink(WHISPER_RES);
    unlink(wav16);

    size_t a = 0, b = strlen(out);
    while (a < b && isspace((unsigned char)out[a])) a++;
    while (b > a && isspace((unsigned char)out[b - 1])) b--;
    if (a > 0 || b < strlen(out)) {
        memmove(out, out + a, b - a);
        out[b - a] = '\0';
    }
    for (char *q = out; *q; q++)
        if (*q == '\n' || *q == '\r')
            *q = ' ';

    if (strcmp(out, "[SOUND]") == 0 ||
        strcmp(out, "[BLANK_AUDIO]") == 0 ||
        strncmp(out, "[ERROR]", 7) == 0)
        return 0;

    return out[0] != '\0';
}
