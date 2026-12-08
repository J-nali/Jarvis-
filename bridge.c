#include "jarvis.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

void a11y_global(const char *action)
{
    char cmd[320];
    snprintf(cmd, sizeof(cmd),
             "curl -s --max-time 3 -X POST %s/global "
             "-H 'Content-Type: application/json' "
             "-d '{\"action\":\"%s\"}' >/dev/null 2>&1",
             A11Y_URL, action);
    system(cmd);
}

void a11y_scroll(const char *dir)
{
    char cmd[320];
    snprintf(cmd, sizeof(cmd),
             "curl -s --max-time 3 -X POST %s/scroll "
             "-H 'Content-Type: application/json' "
             "-d '{\"direction\":\"%s\"}' >/dev/null 2>&1",
             A11Y_URL, dir);
    system(cmd);
}

void a11y_click(const char *text)
{
    char cmd[384];
    snprintf(cmd, sizeof(cmd),
             "curl -s --max-time 3 -X POST %s/click "
             "-H 'Content-Type: application/json' "
             "-d '{\"text\":\"%s\"}' >/dev/null 2>&1",
             A11Y_URL, text);
    system(cmd);
}

void a11y_media(const char *action)
{
    char cmd[320];
    snprintf(cmd, sizeof(cmd),
             "curl -s --max-time 3 -X POST %s/media "
             "-H 'Content-Type: application/json' "
             "-d '{\"action\":\"%s\"}' >/dev/null 2>&1",
             A11Y_URL, action);
    system(cmd);
}

static int lookup_pkg(const char *keyword, char *pkg, size_t pkgsz)
{
    FILE *f = fopen(APPS_TXT, "r");
    if (!f)
        return 0;

    char line[256], name[64], id[192];
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r')
            continue;
        if (sscanf(line, "%63s %191s", name, id) != 2)
            continue;
        char *slash = strchr(id, '/');
        if (slash)
            *slash = '\0';
        if (strcmp(name, keyword) == 0) {
            snprintf(pkg, pkgsz, "%s", id);
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

static void strip_app_word(const char *spoken, const char *prefix,
                           char *keyword, size_t ksz)
{
    const char *key = spoken;
    size_t pl = strlen(prefix);
    if (strncmp(key, prefix, pl) == 0)
        key += pl;
    while (*key == ' ')
        key++;

    size_t i = 0;
    while (key[i] && key[i] != ' ' && i + 1 < ksz) {
        unsigned char c = (unsigned char)key[i];
        if (c == '.' || c == ',' || c == '!' || c == '?' ||
            c == ';' || c == ':')
            break;
        keyword[i++] = (char)tolower(c);
    }
    keyword[i] = '\0';
    while (i > 0 && !isalnum((unsigned char)keyword[i - 1]))
        keyword[--i] = '\0';
}

void app_open(const char *spoken)
{
    char keyword[64], pkg[192], cmd[384];

    strip_app_word(spoken, "open ", keyword, sizeof(keyword));
    if (!keyword[0])
        strip_app_word(spoken, "launch ", keyword, sizeof(keyword));
    if (!keyword[0])
        strip_app_word(spoken, "start ", keyword, sizeof(keyword));

    if (!keyword[0]) {
        speak("Which app?");
        return;
    }
    if (!lookup_pkg(keyword, pkg, sizeof(pkg))) {
        speak("App not found.");
        return;
    }

    snprintf(cmd, sizeof(cmd),
             "curl -s --max-time 5 -X POST %s/open "
             "-H 'Content-Type: application/json' "
             "-d '{\"pkg\":\"%s\"}' >/dev/null 2>&1",
             A11Y_URL, pkg);
    system(cmd);
}

void app_close(const char *spoken)
{
    char keyword[64], pkg[192], cmd[384];
    const char *p = strstr(spoken, "close ");
    const char *pref = "close ";

    if (!p) {
        p = strstr(spoken, "stop ");
        pref = "stop ";
    }
    if (!p) {
        speak("Which app?");
        return;
    }

    strip_app_word(p, pref, keyword, sizeof(keyword));
    if (!keyword[0] || !lookup_pkg(keyword, pkg, sizeof(pkg))) {
        speak("App not found.");
        return;
    }

    snprintf(cmd, sizeof(cmd),
             "curl -s --max-time 5 -X POST %s/close "
             "-H 'Content-Type: application/json' "
             "-d '{\"pkg\":\"%s\"}' >/dev/null 2>&1",
             A11Y_URL, pkg);
    system(cmd);
}
