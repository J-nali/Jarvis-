#include "jarvis.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>

int llama_ask(const char *user_text, char *out, size_t outsz)
{
    out[0] = '\0';
    if (!user_text || !*user_text)
        return 0;

    const char *tmpdir = getenv("TMPDIR");
    if (!tmpdir || !*tmpdir)
        tmpdir = "/data/data/com.termux/files/usr/tmp";

    char req[512], res[256], cmd[1024];
    snprintf(req, sizeof(req), "%s/llama_req.json", tmpdir);
    snprintf(res, sizeof(res), "%s/llama_res.json", tmpdir);

    FILE *f = fopen(req, "w");
    if (!f)
        return 0;

    fprintf(f,
        "{\"messages\":["
        "{\"role\":\"system\",\"content\":"
        "\"You are Jarvis, a concise offline voice assistant on the user's phone. "
        "Reply in one short spoken sentence. No markdown, no lists.\"},"
        "{\"role\":\"user\",\"content\":\"");
    for (const char *p = user_text; *p; p++) {
        if (*p == '\\' || *p == '"')
            fputc('\\', f);
        if (*p == '\n' || *p == '\r')
            fputc(' ', f);
        else
            fputc(*p, f);
    }
    fprintf(f, "\"}],\"max_tokens\":32,\"temperature\":0.3}");
    fclose(f);

    snprintf(cmd, sizeof(cmd),
             "curl -s --max-time 90 -X POST '%s' "
             "-H 'Content-Type: application/json' "
             "-d @'%s' -o '%s' 2>/dev/null",
             LLAMA_URL, req, res);
    if (system(cmd) != 0) {
        unlink(req);
        return 0;
    }
    unlink(req);

    snprintf(cmd, sizeof(cmd),
             "jq -r '.choices[0].message.content // empty' '%s' 2>/dev/null",
             res);
    FILE *p = popen(cmd, "r");
    if (!p) {
        unlink(res);
        return 0;
    }
    if (!fgets(out, (int)outsz, p)) {
        pclose(p);
        unlink(res);
        return 0;
    }
    pclose(p);
    unlink(res);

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

    return out[0] != '\0';
}
