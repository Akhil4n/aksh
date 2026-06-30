#ifndef BUILTINS_H
#define BUILTINS_H

#include "shell.h"

int builtins_is_builtin(const char *name);
int builtins_exec(Command *cmd);

#endif