#ifndef EXPAND_H
#define EXPAND_H

#include "shell.h"

char **expand_argv(char **argv);
char *expand_vars(const char *str);
char *expand_tilde(const char *str);
void expand_free_argv(char **argv);

#endif