#include "builtins.h"
#include "executor.h"
#include "expand.h"

static int apply_redirects(Command *cmd) {
    if (cmd->in_file) {
        int file_desc = open(cmd->in_file, O_RDONLY);
        if (file_desc == -1) {
            perror("Error details");
            return 1;
        }
        dup2(file_desc, STDIN_FILENO);
        close(file_desc);
    }
    if (cmd->out_file) {
        int file_desc; 
        if (!cmd->append) {
            file_desc = open(cmd->out_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        } else {
            file_desc = open(cmd->out_file, O_WRONLY | O_CREAT | O_APPEND, 0644);
        }
        if (file_desc == -1) {
            perror("Error details");
            return 1;
        }
        dup2(file_desc, STDOUT_FILENO);
        close(file_desc);
    }
    if (cmd->err_file) {
        int file_desc = open(cmd->err_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (file_desc == -1) {
            perror("Error details");
            return 1;
        }
        dup2(file_desc, STDERR_FILENO);
        close(file_desc);
    }
    return 0;
}

/* Pipeline impl w chained pipes supported */
static int execute_pipeline(Command *cmd) {
    int prev_fd = -1;
    int fd[2];
    pid_t pids[64];
    int pids_size = 0;
    Command *curr = cmd;
    while (curr) {
        if (curr->op == TOKEN_PIPE) {
            pipe(fd);
        }
        
        /* Splits into 2 processes. Child sets input/output and runs cmd. Parent cleans up/ updates buffer ends and loops to next cmd. */
        pid_t pid1 = fork();
        if (pid1 < 0) {
            printf("Fork failure!");
            return 1;
        } else if (pid1 == 0) {
            if (prev_fd != -1) {
                dup2(prev_fd, STDIN_FILENO);
                close(prev_fd);
            }
            if (curr->op == TOKEN_PIPE) {
                dup2(fd[1], STDOUT_FILENO);
                close(fd[0]);
                close(fd[1]);
            }
            apply_redirects(curr);
            char **exp_argv = expand_argv(curr->argv);
            execvp(exp_argv[0], exp_argv);
            perror(exp_argv[0]);
            exit(127);
        } else {
            if (prev_fd != -1) {
                close(prev_fd);
            }
            if (curr->op == TOKEN_PIPE) {
                close(fd[1]);
                prev_fd = fd[0];
            }
            if (pids_size >= 64) {
                printf("Too many pipes passed in, please limit to 64!\n");
                return 1;
            }
            pids[pids_size] = pid1;
            pids_size += 1;
        }
        if (curr->op != TOKEN_PIPE) {
            break;
        }
        curr = curr->next;
    }
    int status, last = 0;
    for (int i = 0; i < pids_size; i++) {
        waitpid(pids[i], &status, 0);
        last = WEXITSTATUS(status);
    }
    return last;
}

/* Executor while loop to execute cmds */
int executor_run(Command *cmd_list) {

    if (!cmd_list->argv || !cmd_list->argv[0]) {
        return 0;
    }
    
    int exit_code = 0;
    Command *curr = cmd_list;
    while(curr) {
        if (curr->op == TOKEN_PIPE) {
            exit_code = execute_pipeline(curr);
            while (curr->op == TOKEN_PIPE) {
                curr = curr->next;
            }
            curr = curr->next;
            continue;
        }
        if (builtins_is_builtin(curr->argv[0])) {
            int saved_out = dup(STDOUT_FILENO);
            int saved_in  = dup(STDIN_FILENO);
            apply_redirects(curr);
            char **exp_argv = expand_argv(curr->argv);
            Command expanded = *curr;
            expanded.argv = exp_argv;
            exit_code = builtins_exec(&expanded);
            expand_free_argv(exp_argv);
            dup2(saved_out, STDOUT_FILENO);
            dup2(saved_in,  STDIN_FILENO);
            close(saved_out);
            close(saved_in);
        }
        else {
            /* Fork: Child actually runs cmd, parent cleans up. */
            pid_t pid = fork();

            if (pid < 0) {
                printf("Fork failure!");
                return 0;
            } else if (pid == 0) {
                apply_redirects(curr);
                char **exp_argv = expand_argv(curr->argv);
                execvp(exp_argv[0], exp_argv);
                perror(exp_argv[0]);
                exit(127);
            } else {
                int status;
                waitpid(pid, &status, 0);
                exit_code = WEXITSTATUS(status);
                }
        }
        if (curr->op == TOKEN_AND && exit_code != 0) {
            break;
        }

        if (curr->op == TOKEN_OR && exit_code == 0) {
            break;
        }
        curr = curr->next;
    }
    return exit_code;
}
        
    