#include "builtins.h"
#include <limits.h>
#include "shell.h"
#include <unistd.h>


/* Returns 1 if name matches a builtin command, else 0 */
int builtins_is_builtin(const char *name)
{
    char *builtins[] = {"cd", "pwd", "exit", "echo", "export", "unset", "env", "help", NULL};

    for (int i = 0; builtins[i]; i++) {
        if (strcmp(name, builtins[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

/* cd impl */
void cd_exec(char **argv) {
    char *dir = argv[1];
    if (dir == NULL)
        dir = getenv("HOME");
    if (dir == NULL || chdir(dir) != 0)
        perror("cd");
}

/* pwd impl */
void pwd_exec() {
    char buffer[PATH_MAX];
    if (getcwd(buffer, PATH_MAX) == NULL)
        perror("pwd");
    else
        printf("%s\n", buffer);
}

/* exit impl, can put optional exit code */
void exit_exec(char *arg) {
    if (arg == NULL) {
        exit(0);
    } else {
        char *endptr;
        long num = strtol(arg, &endptr, 10);
        if (*endptr != '\0') {
            fprintf(stderr, "exit: invalid argument: %s\n", arg);
            return;
        }
        exit((int)num);
    }
}

/* echo impl */
void echo_exec(char **arg) {
    if (!arg[0]) {
        printf("\n");
        return;
    }
    for (int i = 0; arg[i]; i++) {
        if (!arg[i + 1])
            printf("%s\n", arg[i]);
        else
            printf("%s ", arg[i]);
    }
}

/* env impl */
void env_exec(char **args) {
    for (int i = 0; args[i]; i++) {
        printf("%s\n", args[i]);
    }
}

/* export impl */
void export_exec(char **argv) {
    if (argv[1] == NULL) {
        env_exec(g_shell.env);
        return;
    }
    char *ptr = strchr(argv[1], '=');
    if (ptr == NULL) {
        printf("Invalid export argument!\n");
        return;
    }
    int len = ptr - argv[1];

    int count = 0;
    /* Check if name exists already in env */
    for (int i = 0; g_shell.env[i]; i++) {
        count++;
        if (strncmp(g_shell.env[i], argv[1], len) == 0) {
            char *new = strdup(argv[1]);
            if (new == NULL) { 
                printf("Allocation error!\n"); 
                return; 
            }
            free(g_shell.env[i]);
            g_shell.env[i] = new;
            return;
        }
    }

    char **new = realloc(g_shell.env, (count + 2) * sizeof(char *));
    if (new == NULL) { 
        printf("Allocation error!\n"); 
        return; 
    }
    g_shell.env = new;
    g_shell.env[count] = strdup(argv[1]);
    g_shell.env[count + 1] = NULL;
}

/* unset impl */
void unset_exec(char **argv) {
    if (argv[1] == NULL) {
        env_exec(g_shell.env);
        return;
    }
    int len = strlen(argv[1]);
    int j = -1;
    for (int i = 0; g_shell.env[i]; i++) {
        if (strncmp(g_shell.env[i], argv[1], len) == 0 && g_shell.env[i][len] == '=') {
            j = i;
        }
    }
    if (j < 0) {
        printf("That environment variable does not exist!\n");
        return;
    }

    /* Shift all entries after j left by one to fill the gap */
    for (; g_shell.env[j]; j++) {
        free(g_shell.env[j]);
        g_shell.env[j] = g_shell.env[j + 1];
    }
}

/* help impl */
void help_exec() {
    printf("\n  aksh: a custom Unix shell\n\n");

    printf("  Press ctrl + d to exit\n\n");

    printf("  Builtins\n");
    printf("  %-20s %s\n", "cd [dir]",          "change directory (default: $HOME)");
    printf("  %-20s %s\n", "pwd",                "print working directory");
    printf("  %-20s %s\n", "echo [args]",        "print arguments to stdout");
    printf("  %-20s %s\n", "export NAME=VALUE",  "set an environment variable");
    printf("  %-20s %s\n", "unset NAME",         "remove an environment variable");
    printf("  %-20s %s\n", "env",                "list all environment variables");
    printf("  %-20s %s\n", "exit [code]",        "exit the shell with optional exit code");
    printf("  %-20s %s\n", "help",               "show this help page");

    printf("\n  Operators (chainable)\n");
    printf("  %-20s %s\n", "cmd1 | cmd2",        "pipe stdout of cmd1 into stdin of cmd2");
    printf("  %-20s %s\n", "cmd1 && cmd2",       "run cmd2 only if cmd1 succeeds");
    printf("  %-20s %s\n", "cmd1 || cmd2",       "run cmd2 only if cmd1 fails");
    printf("  %-20s %s\n", "cmd1 ; cmd2",        "run cmd1 then cmd2 unconditionally");

    printf("\n  Redirections\n");
    printf("  %-20s %s\n", "cmd > file",         "redirect stdout to file (overwrite)");
    printf("  %-20s %s\n", "cmd >> file",        "redirect stdout to file (append)");
    printf("  %-20s %s\n", "cmd < file",         "redirect file to stdin");
    printf("  %-20s %s\n", "cmd 2> file",        "redirect stderr to file");

    printf("\n  Expansions\n");
    printf("  %-20s %s\n", "$VAR",               "expand environment variable");
    printf("  %-20s %s\n", "$?",                 "exit status of last command");
    printf("  %-20s %s\n", "$$",                 "PID of the shell process");
    printf("  %-20s %s\n", "~/path",             "expand ~ to $HOME");

    printf("\n  AI\n");
    printf("  %-20s %s\n", "ai <query>", "translate natural language to a shell command using Gemini API");

    printf("\n");
}

int builtins_exec(Command *cmd)
{
    if (strcmp(cmd->argv[0], "cd") == 0) {
        cd_exec(cmd->argv);
    }
    else if (strcmp(cmd->argv[0], "pwd") == 0) {
        pwd_exec();
    }
    else if (strcmp(cmd->argv[0], "exit") == 0) {
        exit_exec(cmd->argv[1]);
    }
    else if (strcmp(cmd->argv[0], "echo") == 0) {
        echo_exec(cmd->argv + 1);
    }
    else if (strcmp(cmd->argv[0], "export") == 0) {
        export_exec(cmd->argv);
    }
    else if (strcmp(cmd->argv[0], "unset") == 0) {
        unset_exec(cmd->argv);
    }
    else if (strcmp(cmd->argv[0], "env") == 0) {
        env_exec(g_shell.env);
    }
    else if (strcmp(cmd->argv[0], "help") == 0) {
        help_exec();
    }
    return 0;
}

