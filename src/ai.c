#include "ai.h"
#include "shell.h"
#include "lexer.h"
#include "parser.h"
#include "executor.h"

int ai_exec(char *query) {

    int status = 0;
    char *api_key = NULL;
    char *check = "GEMINI_API_KEY";
    int len = strlen(check);
    for (int i = 0; g_shell.env[i]; i++) {
        if (strncmp(g_shell.env[i], check, len) == 0 && g_shell.env[i][len] == '=') {
            api_key = g_shell.env[i] + len + 1;
            break;
        }
    }
    if (api_key == NULL) {
        printf("GEMINI_API_KEY environment variable not set. Run: export GEMINI_API_KEY=your_key\n");
        return 1;
    }

    char body[2048];
    snprintf(body, sizeof(body),
        "{\"contents\":[{\"parts\":[{\"text\":"
        "\"You are a shell command translator for a custom Unix shell. "
        "Translate this natural language request into a single shell command. "
        "You can use any standard Unix commands (ls, grep, wc, cat, find, etc.) as well as pipes (|), "
        "redirections (>, <, >>, 2>), logical operators (&& and ||), "
        "environment variables ($VAR, $?, $$), tilde expansion (~), "
        "and these builtins: cd, pwd, echo, export, unset, env, exit, help. "
        "Never use glob patterns (*, ?, []) or awk, sed, or quoted arguments. Prefer simple piped commands."
        "Return ONLY the raw command with no explanation, no markdown, no backticks, no newlines. "
        "If the request is not related to shell commands, return exactly: ERROR\\n"
        "Request: %s\""
        "}]}]}",
        query);

    char cmd[4096];
    snprintf(cmd, sizeof(cmd),
        "curl -s"
        " -X POST"
        " -H 'Content-Type: application/json'"
        " -d '%s'"
        " 'https://generativelanguage.googleapis.com/v1beta/models/gemini-2.5-flash:generateContent?key=%s'",
        body, api_key);

    FILE *fp = popen(cmd, "r");
    if (fp == NULL) {
        printf("Error fetching API response!");
        return 1;
    }

    char response[8192];
    char chunk[256];
    response[0] = '\0';
    while (fgets(chunk, sizeof(chunk), fp))
        strncat(response, chunk, sizeof(response) - strlen(response) - 1);
    pclose(fp);

    char *text_start = strstr(response, "\"text\":");
    if (text_start == NULL) {
        printf("Could not parse response.\n");
        return 1;
    }
    text_start = strchr(text_start + 7, '"');
    if (text_start == NULL) {
        printf("Could not parse response.\n");
        return 1;
    }
    text_start++;
    char *text_end = strchr(text_start, '"');
    if (text_end == NULL) {
        printf("Could not parse response.\n");
        return 1;
    }
    int cmd_len = text_end - text_start;
    char suggested[1024];
    strncpy(suggested, text_start, cmd_len);
    suggested[cmd_len] = '\0';

    if (strncmp(suggested, "ERROR", 5) == 0) {
        printf("Could not translate to a shell command.\n");
        return 1;
    }

    printf("suggested: %s\n", suggested);
    printf("run? [y/n]: ");
    char answer[4];
    fgets(answer, sizeof(answer), stdin);
    if (answer[0] == 'y') {
        Token *tokens = lexer_tokenize(suggested);
        Command *cmd_list = parser_parse(tokens);
        if (cmd_list) {
            status = executor_run(cmd_list);
            parser_free_commands(cmd_list);
        }
        lexer_free_tokens(tokens);
    }
    
    return status;

}
