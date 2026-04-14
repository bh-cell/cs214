#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <fcntl.h>
#include <ctype.h>
#include <sys/stat.h>
#include "command.h"
#include "arraylist.h"
#include <sys/wait.h>
#include <signal.h>

#define BUFSIZE 256
#define MAX_CMD_LEN 1024
#define EXIT_STATUS 10000

void expand_wildcard(char *token, ArrayList *out);
Pipeline parse(char *cmd);
int run_builtin(Command *cmd);
int execute_pipeline(Pipeline *pipeline, int *builtin, int interactive);
void print_exit_status(int status);
void print_prompt();
void input_loop(int fd, int interative);

int cmp(const void *a, const void *b)
{
    const char *sa = *(const char **)a;
    const char *sb = *(const char **)b;
    return strcmp(sa, sb);
}

void expand_wildcard(char *token, ArrayList *out)
{
    if (!strchr(token, '*')) {
        al_add(out, token);
        return;
    }

    char *slash = strrchr(token, '/');
    char dir[BUFSIZE] = ".";
    char *pattern = token;

    if (slash) {
        size_t len = slash - token;
        strncpy(dir, token, len);
        dir[len] = '\0';
        pattern = slash + 1;
    }

    char *star = strchr(pattern, '*');

    char prefix[BUFSIZE], suffix[BUFSIZE];

    size_t pre_len = star - pattern;
    strncpy(prefix, pattern, pre_len);
    prefix[pre_len] = '\0';

    strcpy(suffix, star + 1);

    DIR *d = opendir(dir);
    if (!d) {
        al_add(out, token);
        return;
    }

    ArrayList matches;
    al_init(&matches);

    struct dirent *de;

    while ((de = readdir(d))) {

        char *name = de->d_name;

        if (name[0] == '.' && pattern[0] == '*')
            continue;

        int name_len = strlen(name);
        int suf_len = strlen(suffix);

        if (name_len < pre_len + suf_len)
            continue;

        if (strncmp(name, prefix, pre_len) != 0)
            continue;

        if (strcmp(name + name_len - suf_len, suffix) != 0)
            continue;

        char full[2 * BUFSIZE];

        if (slash) {
            strcpy(full, dir);
            strcat(full, "/");
            strcat(full, name);
        } else {
            strcpy(full, name);
        }

        al_add(&matches, full);
    }

    closedir(d);

    if (matches.size == 0) {
        al_free(&matches);
        al_add(out, token);
        return;
    }

    char **arr = stringlist_to_array(&matches);

    qsort(arr, matches.size, sizeof(char *), cmp);

    for (int i = 0; i < matches.size; i++) {
        al_add(out, arr[i]);
    }

    free(arr);
    al_free(&matches);
}

Pipeline parse(char *cmd) {
    ArrayList tokens;
    al_init(&tokens);
    int i = 0;

    char token[MAX_CMD_LEN];
    int token_len = 0;
    int comment = 0;


    // stage 1 - tokenizing
    // ex: ["grep", "foo", "<", "input.txt", "|", "wc", "-l"]
    while (cmd[i] != '\0') {

        if (cmd[i] == '#') break;

        // in case of leading whitespace
        while (isspace(cmd[i])) i++;
        if (cmd[i] == '\0') break;

        while (cmd[i] != '\0' && !isspace(cmd[i])) {
            if (cmd[i] == '#') {
                comment = 1;
                break;
            }
            token[token_len++] = cmd[i];
            i++;
        }

        if (token_len > 0) {
            token[token_len] = '\0';
            al_add(&tokens, token);
            token_len = 0;
        }

        if (comment) break;
    }

    if (tokens.size == 0) {
        al_free(&tokens);
        Pipeline empty = {NULL, 0};
        return empty;
    }


    // stage 2 - interpretation
    char **final_arr = stringlist_to_array(&tokens);
    int pipe_count = 0;

    for (int i = 0; final_arr[i] != NULL; i++) {
        if (strcmp(final_arr[i], "|") == 0) pipe_count++;
    }

    int num_commands = pipe_count + 1;
    Command *commands = malloc(sizeof(Command) * num_commands);
    for (int i = 0; i < num_commands; i++) {
        commands[i].argv = NULL;
        commands[i].input_file = NULL;
        commands[i].output_file = NULL;
    }

    Pipeline pipeline;
    pipeline.commands = commands;
    pipeline.num_commands = num_commands;

    i = 0;
    int pipeline_arr_index = 0;

    // ex: ["grep", "foo", "<", "input.txt", "|", "wc", "-l", NULL]
    while (final_arr[i] != NULL) {

        Command command;
        command.input_file = NULL;
        command.output_file = NULL;
        ArrayList current_cmd;
        al_init(&current_cmd);

        int input_flag = 0;
        int output_flag = 0;


        while (final_arr[i] != NULL && strcmp(final_arr[i], "|") != 0) {

            if (input_flag) {
                if (strcmp(final_arr[i], "<") == 0 || strcmp(final_arr[i], ">") == 0) {
                    char *err = "syntax error: unexpected token\n";
                    write(STDERR_FILENO, err, strlen(err));
                    al_free(&current_cmd);
                    pipeline_free(&pipeline);
                    al_free(&tokens);
                    free(final_arr);
                    Pipeline empty = {NULL, 0};
                    return empty;
                }

                command.input_file = malloc(strlen(final_arr[i]) + 1);
                strcpy(command.input_file, final_arr[i]);
                input_flag = 0;
                i++;
                continue;
            }

            if (output_flag) {
                if (strcmp(final_arr[i], "<") == 0 || strcmp(final_arr[i], ">") == 0) {
                    char *err = "syntax error: unexpected token\n";
                    write(STDERR_FILENO, err, strlen(err));
                    al_free(&current_cmd);
                    pipeline_free(&pipeline);
                    al_free(&tokens);
                    free(final_arr);
                    Pipeline empty = {NULL, 0};
                    return empty;
                }

                command.output_file = malloc(strlen(final_arr[i]) + 1);
                strcpy(command.output_file, final_arr[i]);
                output_flag = 0;
                i++;
                continue;
            }

            if (strcmp(final_arr[i], "<") == 0) {
                input_flag = 1;
                i++;
                continue;
            }

            if (strcmp(final_arr[i], ">") == 0) {
                output_flag = 1;
                i++;
                continue;
            }



            expand_wildcard(final_arr[i], &current_cmd);
            i++;
        }

        // in syntax error case of double pipe: '| |'
        if (current_cmd.size == 0) {
            char *err = "syntax error: unexpected token '|'\n";
            write(STDERR_FILENO, err, strlen(err));
            
            
            al_free(&current_cmd);
            pipeline_free(&pipeline);
            al_free(&tokens);
            free(final_arr);
            return (Pipeline){NULL, 0};
        }

        if (final_arr[i] != NULL) i++;

        char **final_cmd_arr = stringlist_to_array(&current_cmd);
        command.argv = final_cmd_arr;
        pipeline.commands[pipeline_arr_index++] = command;
        al_free_shallow(&current_cmd);
    }

    al_free(&tokens);
    free(final_arr);
    return pipeline;

}

int run_builtin(Command *cmd)
{
    if (!cmd->argv || !cmd->argv[0]) return EXIT_FAILURE;

    if (strcmp(cmd->argv[0], "exit") == 0) {
        return EXIT_STATUS;
    }

    if (strcmp(cmd->argv[0], "cd") == 0) {
        char *path = cmd->argv[1] ? cmd->argv[1] : getenv("HOME");
        if (chdir(path) != 0) {
            perror("cd");
            return EXIT_FAILURE;
        }
        return EXIT_SUCCESS;
    }

    if (strcmp(cmd->argv[0], "pwd") == 0) {
        char cwd[1024];

        if (getcwd(cwd, sizeof(cwd)) == NULL) {
            perror("pwd");
            return EXIT_FAILURE;
        }

        int fd = STDOUT_FILENO;

        if (cmd->output_file != NULL) {
            fd = open(cmd->output_file, O_WRONLY | O_CREAT | O_TRUNC, 0640);
            if (fd < 0) {
                perror("open");
                return EXIT_FAILURE;
            }
        }

        write(fd, cwd, strlen(cwd));
        write(fd, "\n", 1);

        if (fd != STDOUT_FILENO) close(fd);

        return EXIT_SUCCESS;
    }

    if (strcmp(cmd->argv[0], "which") == 0) {
        if (cmd->argv[1] == NULL || cmd->argv[2] != NULL) {
            return EXIT_FAILURE;
        }

        char *name = cmd->argv[1];

        if (strcmp(name, "cd") == 0 || strcmp(name, "pwd") == 0 || strcmp(name, "which") == 0 || strcmp(name, "exit") == 0) {
            return EXIT_FAILURE;
        }

        const char *paths[] = {"/usr/local/bin/", "/usr/bin/", "/bin/"};

        char fullpath[4 * BUFSIZE];

        for (int i = 0; i < 3; i++) {
            strcpy(fullpath, paths[i]);
            strcat(fullpath, name);

            if (access(fullpath, X_OK) == 0) {
                int fd = STDOUT_FILENO;

                if (cmd->output_file != NULL) {
                    fd = open(cmd->output_file, O_WRONLY | O_CREAT | O_TRUNC, 0640);
                    if (fd < 0) {
                        perror("open");
                        return EXIT_FAILURE;
                    }
                }

                write(fd, fullpath, strlen(fullpath));
                write(fd, "\n", 1);

                if (fd != STDOUT_FILENO) close(fd);
                
                return 0;
            }
        }

        return EXIT_FAILURE;
    }

    return -1; // not builtin
}

int execute_pipeline(Pipeline *p, int *builtin, int interactive)
{
    int in_fd = STDIN_FILENO;
    int pipefd[2];
    pid_t pids[p->num_commands];
    int status = 0;

    for (int i = 0; i < p->num_commands; i++) pids[i] = -1;

    for (int i = 0; i < p->num_commands; i++) {

        Command *cmd = &p->commands[i];

        if (i < p->num_commands - 1) {
            if (pipe(pipefd) < 0) {
                perror("pipe");
                return 1;
            }
        }

        if (cmd->argv && cmd->argv[0] && (
            strcmp(cmd->argv[0], "exit") == 0 ||
            strcmp(cmd->argv[0], "cd") == 0 ||
            strcmp(cmd->argv[0], "pwd") == 0 ||
            strcmp(cmd->argv[0], "which") == 0)) {
            
            if (strcmp(cmd->argv[0], "exit") == 0 || strcmp(cmd->argv[0], "cd") == 0) {
                *builtin = 1;
                pids[i] = -1;
                status = run_builtin(cmd);

                if (status == EXIT_STATUS) {
                    if (in_fd != STDIN_FILENO) close(in_fd);
                    return EXIT_STATUS;
                }
            } else if (strcmp(cmd->argv[0], "pwd") == 0 || strcmp(cmd->argv[0], "which") == 0) {
                pid_t pid = fork();
                if (pid == -1) {
                    perror("fork");
                    return 1;
                }

                if (pid == 0) {
                    signal(SIGINT, SIG_DFL);

                    if (in_fd != STDIN_FILENO) {
                        int fd2 = dup2(in_fd, STDIN_FILENO);
                        if (fd2 == -1) perror("dup2");
                    }

                    if (!interactive && in_fd == STDIN_FILENO && !cmd->input_file) {
                        int devnull = open("/dev/null", O_RDONLY);
                        if (devnull < 0) { perror("open"); exit(1); }
                        int fd2 = dup2(devnull, STDIN_FILENO);
                        if (fd2 == -1) perror("dup2");
                        close(devnull);
                    }

                    if (i < p->num_commands - 1) {
                        int fd2 = dup2(pipefd[1], STDOUT_FILENO);
                        if (fd2 == -1) perror("dup2");
                        close(pipefd[0]);
                        close(pipefd[1]);
                    }
                    // redirection
                    if (cmd->output_file) {
                        int fd = open(cmd->output_file, O_WRONLY | O_CREAT | O_TRUNC, 0640);
                        if (fd < 0) { perror("open"); exit(1); }
                        int fd2 = dup2(fd, STDOUT_FILENO);
                        if (fd2 == -1) perror("dup2");
                        close(fd);
                    }
                    int result = run_builtin(cmd);
                    exit(result);
                }

                // parent
                pids[i] = pid;
                if (in_fd != STDIN_FILENO) close(in_fd);
                if (i < p->num_commands - 1) {
                    close(pipefd[1]);
                    in_fd = pipefd[0];
                }
            }
        } else {
            pid_t pid = fork();
            if (pid == -1) {
                perror("fork");
                return 1;
            }
            pids[i] = pid;

            if (pid == 0) {
                signal(SIGINT, SIG_DFL);
                if (in_fd != STDIN_FILENO) {
                    int fd2 = dup2(in_fd, STDIN_FILENO);
                    if (fd2 == -1) perror("dup2");
                }

                if (!interactive && in_fd == STDIN_FILENO && !cmd->input_file) {
                    int devnull = open("/dev/null", O_RDONLY);
                    if (devnull < 0) { perror("open"); exit(1); }
                    dup2(devnull, STDIN_FILENO);
                    close(devnull);
                }


                if (i < p->num_commands - 1) {
                    int fd2 = dup2(pipefd[1], STDOUT_FILENO);
                    if (fd2 == -1) perror("dup2");
                    close(pipefd[0]);
                    close(pipefd[1]);
                }

                if (cmd->input_file) {
                    int fd = open(cmd->input_file, O_RDONLY);
                    if (fd < 0) { 
                        perror("open"); 
                        exit(1); 
                    }
                    int fd2 = dup2(fd, STDIN_FILENO);
                    if (fd2 == -1) perror("dup2");
                    close(fd);
                }

                if (cmd->output_file) {
                    int fd = open(cmd->output_file, O_WRONLY | O_CREAT | O_TRUNC, 0640);
                    if (fd < 0) { 
                        perror("open"); 
                        exit(1); 
                    }
                    int fd2 = dup2(fd, STDOUT_FILENO);
                    if (fd2 == -1) perror("dup2");
                    close(fd);
                }

                if(cmd->argv && cmd->argv[0] && cmd->argv[0][0] == '/') {
                    execv(cmd->argv[0], cmd->argv);
                } else {
                    char *paths[] = {"/usr/local/bin/", "/usr/bin/", "/bin/"};

                    char fullpath[4 * BUFSIZE];

                    for (int i = 0; i < 3; i++) {
                        strcpy(fullpath, paths[i]);
                        strcat(fullpath, cmd->argv[0]);

                        if (access(fullpath, X_OK) == 0) {
                            execv(fullpath, cmd->argv);
                        }
                    }
                }

                perror("execv");
                exit(1);
            } 


            if (in_fd != STDIN_FILENO) close(in_fd);
            if (i < p->num_commands - 1) {
                close(pipefd[1]);
                in_fd = pipefd[0];
            }
        }

    }

    if (in_fd != STDIN_FILENO) close(in_fd);

    for (int i = 0; i < p->num_commands; i++) {
        if (pids[i] == -1) continue; 

        int s;
        waitpid(pids[i], &s, 0);
        if (i == p->num_commands - 1) {
            status = s;
        }
    }
       
    return status;
}

void print_exit_status(int status) {

    char buf[BUFSIZE];

    if (WIFEXITED(status)) {
        int code = WEXITSTATUS(status);

        if (code != 0) {
            int len = snprintf(buf, sizeof(buf), "Exited with status %d\n", code);
            write(STDOUT_FILENO, buf, len);
        }

    } else if (WIFSIGNALED(status)) {
        write(STDOUT_FILENO, "\n", 1);
        int len = snprintf(buf, sizeof(buf), "Terminated by signal %s\n", strsignal(WTERMSIG(status)));
        write(STDOUT_FILENO, buf, len);
    }
}

void print_prompt() {
    char cwd[1024];
    char *home = getenv("HOME");

    getcwd(cwd, sizeof(cwd));

    if (home && strstr(cwd, home) == cwd) {
        char *suffix = cwd + strlen(home);
        write(STDOUT_FILENO, "~", 1);
        write(STDOUT_FILENO, suffix, strlen(suffix));
    } else {
        write(STDOUT_FILENO, cwd, strlen(cwd));
    }

    write(STDOUT_FILENO, "$ ", 2);
}

void input_loop(int fd, int interactive) {
    char buf[BUFSIZE];
    char cmd[MAX_CMD_LEN];
    int cmd_len = 0;
    int bytes;

    if (interactive) {
        write(STDOUT_FILENO, "Welcome to my shell!\n", 21);
        print_prompt();
    }

    while ((bytes = read(fd, buf, BUFSIZE)) > 0) {
        for (int i = 0; i < bytes; i++) {
            if (buf[i] == '\n') {
                cmd[cmd_len] = '\0';
                Pipeline pipeline = parse(cmd);
                int builtin = 0;

                if (pipeline.num_commands > 0) {
                    int status = execute_pipeline(&pipeline, &builtin, interactive);

                    if (status == EXIT_STATUS) {
                        write(STDOUT_FILENO, "mysh: exiting\n", 14);
                        pipeline_free(&pipeline);
                        return;
                    }

                    if (interactive && !builtin) {
                        print_exit_status(status);
                    }
                }
            
                pipeline_free(&pipeline);
                cmd_len = 0; 

                if (interactive) { 
                    print_prompt(); 
                }
            } else {
                if (cmd_len < MAX_CMD_LEN - 1) {
                    cmd[cmd_len] = buf[i];
                    cmd_len++;
                } else {
                    write(STDERR_FILENO, "error: command too long\n", 14);
                    cmd_len = 0;
                }
            }
        }
    }

    if (bytes == -1) {
        perror("read");
        exit(EXIT_FAILURE);
    }

    if (cmd_len > 0) {
        cmd[cmd_len] = '\0';
        Pipeline pipeline = parse(cmd);
        int builtin = 0;

        if (pipeline.num_commands > 0) {
            int status = execute_pipeline(&pipeline, &builtin, interactive);

            if (status == EXIT_STATUS) {
                write(STDOUT_FILENO, "mysh: exiting\n", 14);
                pipeline_free(&pipeline);
                return;
            }

            if (interactive && !builtin) { 
                print_exit_status(status);
            }
        }

        pipeline_free(&pipeline); 
    }

    if (interactive) {
        write(STDOUT_FILENO, "\nmysh: exiting\n", 15);
    }
}

int main (int argc, char **argv) {
    if (argc > 2) {
        fprintf(stderr, "error: too many arguments\n");
        exit(EXIT_FAILURE);
    }

    signal(SIGINT, SIG_IGN);

    int interactive = 0; // 0 if batch, 1 if interactive
    if (argc == 2) {
        int fd = open(argv[1], O_RDONLY);

        if (fd == -1) {
            fprintf(stderr, "error: cannot open file %s\n", argv[1]);
            exit(EXIT_FAILURE);
        }

        input_loop(fd, 0);
        close (fd);
    } else {
        interactive = isatty(STDIN_FILENO);
        input_loop(STDIN_FILENO, interactive);
    }

    return EXIT_SUCCESS;

}