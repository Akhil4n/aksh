#include <limits.h>
#include "ai.h"
#include "shell.h"
#include "lexer.h"
#include "parser.h"
#include "executor.h"

Shell g_shell;
extern char **environ;

int main(void) {
    char *line;
    int count = 0;
    for (int i = 0; environ[i]; i++) {
        count++;
    }

    /* Starts the shell with the user's exisitng environment vars */
    g_shell.env = malloc((count + 1) * sizeof(char *));
    if (g_shell.env == NULL) {
        printf("Allocation error!");
        return 1;
    }
    for (int i = 0; i < count; i++) {
        g_shell.env[i] = strdup(environ[i]);
    }
    g_shell.env[count] = NULL;

    signals_init();

    while (1) {
        char cwd[PATH_MAX];
        char prompt[PATH_MAX + 16];
        if (getcwd(cwd, sizeof(cwd)) == NULL) {
            snprintf(prompt, sizeof(prompt), "aksh> ");
        } else {
            char *user = getenv("USER");
            char *dir = strrchr(cwd, '/');
            dir = dir ? dir + 1 : cwd;
            snprintf(prompt, sizeof(prompt), "%s@%s %% ", user, dir);
        }
        line = readline(prompt);
        if (!line) {
            break;
        }
        if (*line) {
            add_history(line);
            if (strncmp(line, "ai ", 3) == 0) {
                g_shell.last_status = ai_exec(line + 3);
            } else {
                Token *tokens = lexer_tokenize(line);
                Command *cmd_list = parser_parse(tokens);
                if (cmd_list) {
                    g_shell.last_status = executor_run(cmd_list);
                    parser_free_commands(cmd_list);
                }
                lexer_free_tokens(tokens);
            }
        }
        free(line);
    }

    return 0;
}