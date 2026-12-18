#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "pus.h"

/* Room for the line, a CR/LF pair and the terminator; a longer line is cut and drained */
#define LINE_BUF_SIZE (PUS_MAX_LINE_CHARS + 3u)

static void trim_eol(char *s)
{
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) s[--n] = '\0';
}

/* Discards the rest of an over-long line. */
static void drain_line(void)
{
    int c;
    while ((c = getchar()) != EOF && c != '\n') {}
}

static int is_quit(const char *line)
{
    const char *word = "quit";

    while (isspace((unsigned char)*line)) line++;
    for (; *word; word++, line++) {
        if (tolower((unsigned char)*line) != *word) return 0;
    }
    return pus_line_is_blank(line);
}

int main(void)
{
    struct pus_app app;
    pus_app_init(&app, PUS_DEFAULT_APID);

    char line[LINE_BUF_SIZE];
    while (fgets(line, sizeof line, stdin) != NULL) {
        if (strchr(line, '\n') == NULL && strlen(line) == sizeof line - 1) drain_line();
        trim_eol(line);
        if (is_quit(line)) break;

        struct pus_replies replies;
        char text[PUS_MAX_OUTPUT_CHARS];
        pus_app_process_line(&app, line, &replies);
        if (pus_format_replies(&replies, text, sizeof text) > 0) fputs(text, stdout);
        fflush(stdout);
    }

    return 0;
}
