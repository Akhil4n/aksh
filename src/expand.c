#include "expand.h"
#include <ctype.h>
#include "shell.h"


char *resize_str(int i, int j, char* curr, int curr_len, int* out_advance) {
    int name_len = j - i - 1;
    int replace_len = j - i;
    char var[name_len + 1];
    strncpy(var, curr + i + 1, name_len);
    var[name_len] = '\0';

    int val_len = 0;
    char *val = NULL;
    for (int k = 0; g_shell.env[k]; k++) {
        if (strncmp(g_shell.env[k], var, name_len) == 0 && g_shell.env[k][name_len] == '=') {
            val = g_shell.env[k] + name_len + 1;
            val_len = strlen(val);
            break;
        }
    }

    /* build new string, before + val + after */
    char *new = malloc(curr_len - replace_len + val_len + 1);
    if (new == NULL) {
        printf("Allocation error!");
        return NULL;
    }

    strncpy(new, curr, i);
    if (val)
        strncpy(new + i, val, val_len);
    strcpy(new + i + val_len, curr + i + replace_len);
    *out_advance = val_len;
    return new;
}


char *expand_vars(const char *str) {
    char *curr = strdup(str);
    if (!curr)
        return NULL;
    int curr_len = strlen(curr);

    int i = 0;
    while (curr[i]) {
        if (curr[i] != '$') {
            i += 1;
            continue;
        }

        if (curr[i + 1] == '?') {
            char buf[16];
            int len = snprintf(buf, sizeof(buf), "%d", g_shell.last_status);
            int new_len = curr_len - 2 + len;
            char *new = malloc(new_len + 1);
            if (!new) { free(curr); return NULL; }
            strncpy(new, curr, i);
            strncpy(new + i, buf, len);
            strcpy(new + i + len, curr + i + 2);
            free(curr);
            curr = new;
            curr_len = new_len;
            i += len;
            continue;
        }

        if (curr[i + 1] == '$') {
            char buf[16];
            int len = snprintf(buf, sizeof(buf), "%d", getpid());
            int new_len = curr_len - 2 + len;
            char *new = malloc(new_len + 1);
            if (!new) { free(curr); return NULL; }
            strncpy(new, curr, i);
            strncpy(new + i, buf, len);
            strcpy(new + i + len, curr + i + 2);
            free(curr);
            curr = new;
            curr_len = new_len;
            i += len;
            continue;
        }

        int j = i + 1;
        while (isalnum(curr[j]) || curr[j] == '_')
            j += 1;

        int out_advance;
        char *new = resize_str(i, j, curr, curr_len, &out_advance);
        free(curr);
        curr = new;
        curr_len = strlen(curr);
        i += out_advance;
    }

    return curr;
}

char *expand_tilde(const char *str) {
    int str_len = strlen(str);
    if (str[0] == '~') {
        char *add = getenv("HOME");
        if (add == NULL) {
            printf("HOME not set as an environment variable!");
            return NULL;
        }
        int i = strlen(add);
        char *new = malloc(i + str_len + 1);
        if (new == NULL) {
            printf("Allocation error!");
            return NULL;
        }
        strncpy(new, add, i);
        strcpy(new + i, str + 1);
        return new;
    }
    return strdup(str);
}

char **expand_argv(char **str) {
    int count = 0;
    for (int i = 0; str[i]; i++) {
        count++;
    }

    char **expanded_argv = malloc((count + 1) * sizeof(char*));
    if (expanded_argv == NULL) {
        printf("Allocation error!");
        return NULL;
    }

    for (int i = 0; str[i]; i++) {
        expanded_argv[i] = expand_tilde(expand_vars(str[i]));
    }
    expanded_argv[count] = NULL;
    return expanded_argv;
}

void expand_free_argv(char **argv) {
    for (int i = 0; argv[i]; i++) {
        free(argv[i]);
    }

    free(argv);
}

