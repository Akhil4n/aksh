#include "parser.h"

/* calloc sets all fields to NULL/0, so op defaults to TOKEN_EOF (enum value 0) automatically */
Command *new_command() {
    Command *new = calloc(1, sizeof(Command));
    if (new == NULL) {
        printf("Allocation error!");
        return NULL;
    }
    return new;
}

/* Append a word to cmd->argv, growing the array with realloc */
void add_arg(Command *cmd, char *word) {
    if (cmd->argv == NULL) {
        /* allocate space for word, NULL */
        cmd->argv = malloc(2 * sizeof(char*));
        if (cmd->argv == NULL) {
            printf("Allocation error!");
            return;
        }
        cmd->argv[0] = strdup(word);
        cmd->argv[1] = NULL;
    }
    else {
        /* Count existing args, realloc for one more + NULL term */
        int count = 0;
        while (cmd->argv[count] != NULL) {
            count++;
        }
        char **temp = realloc(cmd->argv, (count + 2) * sizeof(char*));
        if (temp == NULL) {
            printf("Allocation error!");
            return;
        }
        cmd->argv = temp;
        cmd->argv[count] = strdup(word);
        cmd->argv[count + 1] = NULL;
    }
}

/* Convert token list into Command linked list */
Command *parser_parse(Token *tokens) {

    Command *head = new_command();
    if (head == NULL) {
        return NULL;
    }
    Command *current = head;
    Token *curr = tokens;

    while (curr->type != TOKEN_EOF) {
        switch(curr->type) {
            case TOKEN_WORD:
                add_arg(current, curr->value);
                break;
            case TOKEN_REDIR_IN:
                current->in_file = strdup(curr->next->value);
                curr = curr->next;
                break;
            case TOKEN_REDIR_OUT:
                current->out_file = strdup(curr->next->value);
                curr = curr->next;
                break;
            case TOKEN_REDIR_APPEND:
                current->out_file = strdup(curr->next->value);
                current->append = 1;
                curr = curr->next;
                break;
            case TOKEN_REDIR_ERR:
                current->err_file = strdup(curr->next->value);
                curr = curr->next;
                break;
            default:
                /* cases for operators (|, &&, ||, ;) store it on the current command, then start new command for whatever comes after */
                current->op = curr->type;
                Command *new = new_command();
                if (new == NULL) {
                    return NULL;
                }
                current->next = new;
                current = new;
        }
        curr = curr->next;
    }

    return head;
}

/* Free the entire command list including all argv strings and redirect paths. */
void parser_free_commands(Command *head) {
    Command *current = head;
    while (current) {
        Command *temp = current->next;

        if (current->argv) {
            for (int i = 0; current->argv[i]; i++) {
            free(current->argv[i]);
            }
            free(current->argv);
        }

        if (current->in_file) {
            free(current->in_file);
        }
        if (current->out_file) {
            free(current->out_file);
        }
        if (current->err_file) {
            free(current->err_file);
        }
        free(current);
        current = temp;
    }
}