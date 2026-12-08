#include "jarvis.h"
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static piper_synthesizer *g_synth = NULL;
static int g_rate = 22050;
static FILE *g_player = NULL;
static int g_player_rate = 0;

int tts_init(const char *model, const char *config, const char *espeak)
{
    g_synth = piper_create(model, config, espeak);
    return g_synth ? 0 : -1;
}

void tts_shutdown(void)
{
    player_close();
    if (g_synth) {
        piper_free(g_synth);
        g_synth = NULL;
    }
}

void tts_prime(void)
{
    if (!g_synth) return;
    piper_synthesize_options opts = piper_default_synthesize_options(g_synth);
    if (piper_synthesize_start(g_synth, "Ready.", &opts) == 0) {
        piper_audio_chunk chunk;
        while (1) {
            int r = piper_synthesize_next(g_synth, &chunk);
            if (r == PIPER_DONE || r != PIPER_OK)
                break;
        }
    }
}

void player_close(void)
{
    if (g_player) {
        pclose(g_player);
        g_player = NULL;
        g_player_rate = 0;
    }
}

static FILE *player_ensure(int rate)
{
    if (g_player && g_player_rate == rate)
        return g_player;
    player_close();
    char cmd[160];
    snprintf(cmd, sizeof(cmd), "play -q -t s16 -r %d -c 1 -", rate);
    g_player = popen(cmd, "w");
    if (!g_player)
        return NULL;
    setvbuf(g_player, NULL, _IONBF, 0);
    g_player_rate = rate;
    return g_player;
}

static void write_s16(FILE *p, const float *samples, size_t n)
{
    if (!p || !samples || !n)
        return;
    for (size_t i = 0; i < n; i++) {
        float x = samples[i];
        if (x > 1.f) x = 1.f;
        if (x < -1.f) x = -1.f;
        int16_t s = (int16_t)(x * 32767.f);
        fwrite(&s, 2, 1, p);
    }
}

void speak(const char *text)
{
    if (!text || !*text || !g_synth)
        return;

    int rate = g_rate;
    FILE *player = NULL;
    char buf[MAX_CMD];
    strncpy(buf, text, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';

    char *start = buf;
    while (*start) {
        while (*start == ' ')
            start++;
        if (!*start)
            break;

        char *end = start;
        while (*end && *end != '.' && *end != '!' && *end != '?')
            end++;

        char save = *end;
        if (*end)
            *end = '\0';

        if (*start) {
            piper_synthesize_options opts = piper_default_synthesize_options(g_synth);
            opts.length_scale = 0.88f;
            if (piper_synthesize_start(g_synth, start, &opts) == 0) {
                piper_audio_chunk chunk;
                while (1) {
                    int r = piper_synthesize_next(g_synth, &chunk);
                    if (chunk.num_samples && chunk.samples) {
                        rate = chunk.sample_rate;
                        g_rate = rate;
                        player = player_ensure(rate);
                        write_s16(player, chunk.samples, chunk.num_samples);
                    }
                    if (r == PIPER_DONE || r != PIPER_OK)
                        break;
                }
            }
        }

        if (save) {
            *end = save;
            start = end + 1;
        } else {
            break;
        }
    }
    player_close();
}
