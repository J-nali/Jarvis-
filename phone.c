#include "jarvis.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

enum { PENDING_NONE = 0, PENDING_CALL, PENDING_SMS };

static int  g_pending = PENDING_NONE;
static char g_pend_num[64];
static char g_pend_body[256];
static char g_pend_name[64];

void phone_pending_clear(void)
{
    g_pending = PENDING_NONE;
    g_pend_num[0] = '\0';
    g_pend_body[0] = '\0';
    g_pend_name[0] = '\0';
}

int phone_has_pending(void)
{
    return g_pending != PENDING_NONE;
}

static int lookup_contact(const char *name, char *num, size_t nsz)
{
    FILE *f = fopen(CONTACTS_TXT, "r");
    if (!f)
        return 0;
    char line[128], key[64], val[64];
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r')
            continue;
        if (sscanf(line, "%63s %63s", key, val) != 2)
            continue;
        if (strcmp(key, name) == 0) {
            snprintf(num, nsz, "%s", val);
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

static int resolve_number(const char *who, char *num, size_t nsz)
{
    if (!who || !*who)
        return 0;
    int dig = 0;
    for (const char *p = who; *p; p++)
        if (*p >= '0' && *p <= '9')
            dig++;
    if (dig >= 7) {
        size_t i = 0;
        for (const char *p = who; *p && i + 1 < nsz; p++)
            if ((*p >= '0' && *p <= '9') || *p == '+')
                num[i++] = *p;
        num[i] = '\0';
        return i > 0;
    }
    return lookup_contact(who, num, nsz);
}

static void format_num_spoken(const char *num, char *out, size_t outsz)
{
    size_t i = 0, o = 0;
    while (num[i] && o + 2 < outsz) {
        out[o++] = num[i++];
        if (i % 4 == 0 && num[i] && o + 1 < outsz)
            out[o++] = ' ';
    }
    out[o] = '\0';
}

static void bridge_call_dial(const char *num)
{
    char cmd[320];
    snprintf(cmd, sizeof(cmd),
             "curl -s --max-time 5 -X POST %s/call "
             "-H 'Content-Type: application/json' "
             "-d '{\"number\":\"%s\"}' >/dev/null 2>&1",
             A11Y_URL, num);
    system(cmd);
}

static void bridge_sms_compose(const char *num, const char *body)
{
    char cmd[640];
    /* body must not contain " — strip double quotes */
    char safe[256];
    size_t j = 0;
    for (size_t i = 0; body && body[i] && j + 1 < sizeof(safe); i++) {
        if (body[i] != '"' && body[i] != '\\')
            safe[j++] = body[i];
    }
    safe[j] = '\0';
    snprintf(cmd, sizeof(cmd),
             "curl -s --max-time 5 -X POST %s/sms "
             "-H 'Content-Type: application/json' "
             "-d '{\"number\":\"%s\",\"body\":\"%s\"}' >/dev/null 2>&1",
             A11Y_URL, num, safe[0] ? safe : "Hello");
    system(cmd);
}

int phone_start_call(const char *who)
{
    char num[64], spoken[80], line[192];
    if (!who || !*who) {
        speak("Call who?");
        return 1;
    }
    if (!resolve_number(who, num, sizeof(num))) {
        speak("I could not find that contact.");
        return 0;
    }
    snprintf(g_pend_name, sizeof(g_pend_name), "%s", who);
    snprintf(g_pend_num, sizeof(g_pend_num), "%s", num);
    g_pend_body[0] = '\0';
    g_pending = PENDING_CALL;

    format_num_spoken(num, spoken, sizeof(spoken));
    snprintf(line, sizeof(line),
             "%s is %s. Should I dial now?", who, spoken);
    speak(line);
    return 1; /* listen for yes/no */
}

int phone_start_sms(const char *who, const char *body)
{
    char num[64], spoken[80], line[320];
    if (!who || !*who) {
        speak("Text who?");
        return 1;
    }
    if (!resolve_number(who, num, sizeof(num))) {
        speak("I could not find that contact.");
        return 0;
    }
    if (!body || !*body)
        body = "Hello";

    snprintf(g_pend_name, sizeof(g_pend_name), "%s", who);
    snprintf(g_pend_num, sizeof(g_pend_num), "%s", num);
    snprintf(g_pend_body, sizeof(g_pend_body), "%s", body);
    g_pending = PENDING_SMS;

    format_num_spoken(num, spoken, sizeof(spoken));
    snprintf(line, sizeof(line),
             "Message to %s at %s: %s. Should I send it now?",
             who, spoken, body);
    speak(line);
    return 1;
}

/* Handle yes/no while pending. Returns 1 if consumed. *follow = next followup flag */
int phone_handle_confirm(const char *command, int *follow)
{
    if (g_pending == PENDING_NONE)
        return 0;

    if (strstr(command, "yes") || strstr(command, "yeah") ||
        strstr(command, "do it") || strstr(command, "confirm") ||
        strstr(command, "send it") || strstr(command, "dial") ||
        strcmp(command, "ok") == 0 || strcmp(command, "okay") == 0) {
        if (g_pending == PENDING_CALL) {
            bridge_call_dial(g_pend_num);
            speak("Dialing.");
        } else if (g_pending == PENDING_SMS) {
            bridge_sms_compose(g_pend_num, g_pend_body);
            speak("Opening messages.");
        }
        phone_pending_clear();
        *follow = 0;
        return 1;
    }

    if (strstr(command, "no") || strstr(command, "cancel") ||
        strstr(command, "never mind") || strstr(command, "stop")) {
        speak("Cancelled.");
        phone_pending_clear();
        *follow = 0;
        return 1;
    }

    speak("Please say yes or no.");
    *follow = 1;
    return 1;
}
