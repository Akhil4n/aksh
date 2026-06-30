#ifndef SHELL_H
#define SHELL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <glob.h>
#include <readline/readline.h>
#include <readline/history.h>

/* Token types */
typedef enum e_token_type {
    TOKEN_WORD,         /* any word */
    TOKEN_PIPE,         /* |  */
    TOKEN_REDIR_IN,     /* <  */
    TOKEN_REDIR_OUT,    /* >  */
    TOKEN_REDIR_APPEND, /* >> */
    TOKEN_REDIR_ERR,    /* 2> */
    TOKEN_AND,          /* && */
    TOKEN_OR,           /* || */
    TOKEN_SEMICOL,      /* ;  */
    TOKEN_EOF,
} TokenType;

/* Token struct */
typedef struct s_token {
    TokenType type;
    char *value;
    struct s_token *next;
} Token;

/* Command struct */
typedef struct s_cmd {
    char **argv;
    char *in_file;
    char *out_file;
    char *err_file;
    int append;
    TokenType op;
    struct s_cmd *next;
} Command;

/* Shell struct */
typedef struct s_shell {
    char **env;
    char **aliases;
    int last_status;
    char *hist_path;
    char *rc_path;
} Shell;

extern Shell g_shell;

void signals_init(void);

#endif