#ifndef LEXER_H
#define LEXER_H

#include "shell.h"
Token *lexer_tokenize(const char *input);
void lexer_free_tokens(Token *head);

#endif