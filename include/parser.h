#ifndef PARSER_H
#define PARSER_H

#include "shell.h"
Command *parser_parse(Token *tokens);
void parser_free_commands(Command *head);

#endif