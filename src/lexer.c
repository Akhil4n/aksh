#include "lexer.h"

/* Allocate a new Token with the given type and a strdup'd value.
   value is NULL for operator tokens that have no string value. */
Token *new_token(TokenType type, char *value) {
    Token *create = malloc(sizeof(Token));
    if (create == NULL) {
        return NULL;
    }

    create->type = type;
    if (value != NULL) {
        create->value = strdup(value);
    } else {
        create->value = NULL;
    }

    create->next = NULL;
    return create;
}

/* Append a token to the end of the linked list.
   Uses Token ** so the head pointer can be updated when the list is empty. */
void append_token(Token **head, Token *new) {
    if (*head == NULL) {
        *head = new;
        return;
    }

    Token *curr = *head;
    while (curr->next) {
        curr = curr->next;
    }
    curr->next = new;
}

/* Walk the input string to produc Token linked list */
Token *lexer_tokenize(const char *input) {
    Token *head = NULL;
    int i = 0;

    while (input[i] != '\0') {
        char curr = input[i];
        TokenType type;
        char *value = NULL;

        switch (curr) {
            case ' ':
                /* Skip whitespace */
                i += 1;
                continue;

            case '<':
                type = TOKEN_REDIR_IN;
                i += 1;
                break;

            case '|':
                /* check if elem is logical OR || or just pipe | */
                if (input[i + 1] == '|') {
                    type = TOKEN_OR;
                    i += 2;
                } else {
                    type = TOKEN_PIPE;
                    i += 1;
                }
                break;

            case '>':
                /* check if elem is append >> or jsut > */
                if (input[i + 1] == '>') {
                    type = TOKEN_REDIR_APPEND;
                    i += 2;
                } else {
                    type = TOKEN_REDIR_OUT;
                    i += 1;
                }
                break;

            case ';':
                type = TOKEN_SEMICOL;
                i += 1;
                break;

            default:
                if (input[i] == '2' && input[i + 1] == '>') {
                    type = TOKEN_REDIR_ERR;
                    i += 2;
                } else if (input[i] == '&' && input[i + 1] == '&') {
                    type = TOKEN_AND;
                    i += 2;
                } else {
                    type = TOKEN_WORD;
                    int start = i;
                    while (input[i] && input[i] != ' ' && input[i] != '|'
                           && input[i] != '<' && input[i] != '>'
                           && input[i] != ';' && input[i] != '&') {
                        i += 1;
                    }
                    /* strndup extracts exactly the word as a new heap string */
                    value = strndup(input + start, i - start);
                }
        }

        append_token(&head, new_token(type, value));
        free(value);
        value = NULL;
    }

    /* terminate the list with EOF so the parser knows when to stop */
    append_token(&head, new_token(TOKEN_EOF, NULL));
    return head;
}

void lexer_free_tokens(Token *head) {
    Token *curr = head;
    while (curr) {
        Token *temp = curr->next;
        free(curr->value);
        free(curr);
        curr = temp;
    }
}