#ifndef JARVIS_H
#define JARVIS_H

#include <stddef.h>
#include <stdio.h>
#include <piper.h>

#define MAX_CMD     512
#define MAX_TEXT    1024
#define CMD_SECS    4

#define WAKE_FIFO   "/data/data/com.termux/files/usr/tmp/jarvis_wake.fifo"
#define WHISPER_REQ "/data/data/com.termux/files/home/whisper.cpp/daemon/request"
#define WHISPER_RES "/data/data/com.termux/files/home/whisper.cpp/daemon/result"
#define LLAMA_URL   "http://127.0.0.1:8080/v1/chat/completions"
#define APPS_TXT    "/data/data/com.termux/files/home/c/apps.txt"
#define A11Y_URL    "http://127.0.0.1:7333"
#define CONTACTS_TXT "/data/data/com.termux/files/home/c/contacts.txt"

/* --- TTS --- */
void speak(const char *text);
void player_close(void);
int  tts_init(const char *model, const char *config, const char *espeak);
void tts_shutdown(void);
void tts_prime(void);

/* --- Wake --- */
void wake_fifo_drain(void);
int  wait_lowwi_wake(void);

/* --- STT --- */
int  listen_once(char *out, size_t outsz, int secs);

/* --- LLM --- */
int  llama_ask(const char *user_text, char *out, size_t outsz);

/* --- Bridge / apps --- */
void a11y_global(const char *action);
void a11y_scroll(const char *dir);
void a11y_click(const char *text);
void a11y_media(const char *action);
void app_open(const char *spoken);
void app_close(const char *spoken);

/* --- Phone (call / SMS with confirm) --- */
void phone_pending_clear(void);
int  phone_has_pending(void);
int  phone_start_call(const char *who);
int  phone_start_sms(const char *who, const char *body);
int  phone_handle_confirm(const char *command, int *follow);

/* --- Commands --- */
void get_time(char *buffer, size_t size);
void get_date(char *buffer, size_t size);
int  command_processor(const char *command);
char *process_input(char *input);

#endif
