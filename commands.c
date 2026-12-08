#include "jarvis.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

void get_time(char *buffer, size_t size)
{
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    strftime(buffer, size, "The time is %I %M %p", t);
}

void get_date(char *buffer, size_t size)
{
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    strftime(buffer, size, "Today is %A, %B %d", t);
}

char *process_input(char *input)
{
    size_t n = strlen(input);
    char *command = malloc(n + 1);
    if (!command)
        return NULL;
    memcpy(command, input, n + 1);
    for (size_t i = 0; command[i]; i++)
        command[i] = (char)tolower((unsigned char)command[i]);
    size_t len = strlen(command);
    while (len > 0 &&
           (command[len - 1] == '.' || command[len - 1] == '!' ||
            command[len - 1] == '?' || command[len - 1] == ',' ||
            isspace((unsigned char)command[len - 1]))) {
        command[--len] = '\0';
    }
    return command;
}

int command_processor(const char *command)
{
    if (!command || !*command)
        return 0;

    /* ---- pending call/SMS yes/no first ---- */
    if (phone_has_pending()) {
        int follow = 0;
        if (phone_handle_confirm(command, &follow))
            return follow;
    }

    if (strstr(command, "never mind") || strstr(command, "cancel") ||
        strstr(command, "that's all") || strstr(command, "thank you")) {
        phone_pending_clear();
        speak("OK.");
        return 0;
    }

    /* ---- call NAME or number ---- */
    if (strncmp(command, "call ", 5) == 0) {
        const char *w = command + 5;
        while (*w == ' ')
            w++;
        return phone_start_call(w);
    }

    /* ---- text / message / sms NAME body ---- */
    if (strncmp(command, "text ", 5) == 0 ||
        strncmp(command, "message ", 8) == 0 ||
        strncmp(command, "sms ", 4) == 0) {
        const char *p = command;
        if (strncmp(p, "text ", 5) == 0)
            p += 5;
        else if (strncmp(p, "message ", 8) == 0)
            p += 8;
        else
            p += 4;
        while (*p == ' ')
            p++;
        char who[64];
        size_t i = 0;
        while (p[i] && p[i] != ' ' && i + 1 < sizeof(who)) {
            who[i] = p[i];
            i++;
        }
        who[i] = '\0';
        const char *body = p + i;
        while (*body == ' ')
            body++;
        return phone_start_sms(who, body[0] ? body : "Hello");
    }

    /* --- silent Bridge actions --- */
    if (strstr(command, "open ") || strstr(command, "launch ")) {
        app_open(command);
        return 1;
    }
    if (strstr(command, "close ") ||
        (strstr(command, "stop ") &&
         !strstr(command, "stop listening") &&
         !strstr(command, "goodbye"))) {
        app_close(command);
        return 1;
    }

    if (strstr(command, "go back") || strcmp(command, "back") == 0) {
        a11y_global("back");
        return 1;
    }
    if (strstr(command, "home screen")) {
        a11y_global("home");
        return 1;
    }
    if (strstr(command, "scroll down") || strstr(command, "swipe down") ||
        strstr(command, "page down")) {
        a11y_scroll("down");
        return 1;
    }
    if (strstr(command, "scroll up") || strstr(command, "swipe up") ||
        strstr(command, "page up")) {
        a11y_scroll("up");
        return 1;
    }
    if (strstr(command, "pause")) {
        a11y_media("pause");
        return 1;
    }
    if (strstr(command, "play video") || strcmp(command, "play") == 0 ||
        strstr(command, "resume")) {
        a11y_media("play_pause");
        return 1;
    }
    if (strncmp(command, "tap ", 4) == 0 || strncmp(command, "click ", 6) == 0) {
        const char *t =
            strncmp(command, "tap ", 4) == 0 ? command + 4 : command + 6;
        while (*t == ' ')
            t++;
        if (*t) {
            char label[96];
            snprintf(label, sizeof(label), "%s", t);
            if (label[0] >= 'a' && label[0] <= 'z')
                label[0] = (char)(label[0] - 32);
            a11y_click(label);
            a11y_click(t);
        }
        return 1;
    }

    if (strstr(command, "hello jarvis") ||
        (strstr(command, "hey") && !strstr(command, "hey jarvis"))) {
        speak("Yes sir.");
        return 1;
    }

    if (strstr(command, "goodbye") || strstr(command, "bye") ||
        strstr(command, "exit") || strstr(command, "quit") ||
        (strstr(command, "stop") && !strstr(command, "stop listening"))) {
        speak("Goodbye.");
        tts_shutdown();
        exit(0);
    }

    if (strstr(command, "time")) {
        char temp[128];
        get_time(temp, sizeof(temp));
        speak(temp);
        return 1;
    }
    if (strstr(command, "date")) {
        char temp[128];
        get_date(temp, sizeof(temp));
        speak(temp);
        return 1;
    }

    {
        char reply[512];
        if (llama_ask(command, reply, sizeof(reply))) {
            printf("Reply: %s\n", reply);
            speak(reply);
            return 1;
        }
        speak("Sorry.");
        return 0;
    }
}
