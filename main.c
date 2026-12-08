#include "jarvis.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    const char *piper_model =
        "/data/data/com.termux/files/home/c/piper-models/en_GB-alan-low.onnx";
    const char *piper_config =
        "/data/data/com.termux/files/home/c/piper-models/en_GB-alan-low.onnx.json";
    const char *piper_espeak =
        "/data/data/com.termux/files/home/piper-tts/piper1-gpl/libpiper/install/share/espeak-ng-data";

    const char *m = getenv("PIPER_MODEL");
    const char *c = getenv("PIPER_CONFIG");
    const char *e = getenv("PIPER_ESPEAK");
    if (m) piper_model = m;
    if (c) piper_config = c;
    if (e) piper_espeak = e;

    printf("================================================================\n");
    printf("==== JARVIS — modular · Lowwi + Whisper + Llama + Piper + Bridge\n");
    printf("================================================================\n\n");

    if (tts_init(piper_model, piper_config, piper_espeak) != 0) {
        fprintf(stderr, "Piper failed to load\n");
        return 1;
    }
    tts_prime();

    speak("Jarvis is online.");
    char heard[MAX_TEXT];
    int followup = 0;

    while (1) {
        if (!followup) {
            if (wait_lowwi_wake() != 0) {
                fprintf(stderr, "wake failed or interrupted\n");
                continue;
            }
            wake_fifo_drain();
            usleep(80000);
        } else {
            wake_fifo_drain();
            usleep(200000);
            printf("[follow-up — listening]\n");
            fflush(stdout);
        }

        printf("[command — listening, max %ds]\n", CMD_SECS);
        fflush(stdout);

        if (!listen_once(heard, sizeof(heard), CMD_SECS)) {
            printf("(no speech)\n");
            followup = 0;
            wake_fifo_drain();
            usleep(100000);
            continue;
        }
        printf("You: %s\n", heard);
        fflush(stdout);

        char *cmd = process_input(heard);
        if (!cmd || cmd[0] == '\0') {
            free(cmd);
            followup = 0;
            wake_fifo_drain();
            continue;
        }

        followup = command_processor(cmd);
        free(cmd);

        wake_fifo_drain();
        usleep(150000);
    }
    return 0;
}
