#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <ctype.h>
#include <sys/stat.h>
#include "command.h"
#include "arraylist.h"

#define BUFSIZE 256
#define MAX_CMD_LEN 1024


Pipeline parse(char *cmd);
void input_loop(int fd, int interative);


Pipeline parse(char *cmd) {
    ArrayList tokens;
    al_init(&tokens);
    int i = 0;

    char token[MAX_CMD_LEN];
    int token_len = 0;


    // stage 1 - tokenizing
    // ex: ["grep", "foo", "<", "input.txt", "|", "wc", "-l"]
    while (cmd[i] != '\0') {

        if (cmd[i] == '#') break;

        // in case of leading whitespace
        while (isspace(cmd[i])) i++;
        if (cmd[i] == '\0') break;

        while (cmd[i] != '\0' && !isspace(cmd[i])) {
            token[token_len++] = cmd[i];
            i++;
        }

        token[token_len] = '\0';
        al_add(&tokens, token);
        token_len = 0;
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

            if (input_flag) {
                command.input_file = malloc(strlen(final_arr[i]) + 1);
                strcpy(command.input_file, final_arr[i]);
                input_flag = 0;
                i++;
                continue;
            }

            if (output_flag) {
                command.output_file = malloc(strlen(final_arr[i]) + 1);
                strcpy(command.output_file, final_arr[i]);
                output_flag = 0;
                i++;
                continue;
            }


            al_add(&current_cmd, final_arr[i]);
            i++;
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

void input_loop(int fd, int interactive) {
    char buf[BUFSIZE];
    char cmd[MAX_CMD_LEN];
    int cmd_len = 0;
    int bytes;

    if (interactive) {
        write(STDOUT_FILENO, "Welcome to my shell!\n", 21);
    }

    while ((bytes = read(fd, buf, BUFSIZE)) > 0) {

        for (int i = 0; i < bytes; i++) {
            if (buf[i] == '\n') {
                cmd[cmd_len] = '\0';
                Pipeline pipeline = parse(cmd);
                // call execute(&pipeline);
                pipeline_free(&pipeline);
                cmd_len = 0;
            } else {
                if (cmd_len < MAX_CMD_LEN - 1) {
                    cmd[cmd_len] = buf[i];
                    cmd_len++;
                } else {
                    fprintf(stderr, "error: command too long\n");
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
        // call execute(&pipeline);
        pipeline_free(&pipeline);
    }

    if (interactive) {
        write(STDOUT_FILENO, "Goodbye!\n", 9);
    }


}




int main (int argc, char **argv) {
    if (argc > 2) {
        fprintf(stderr, "error: too many arguements\n");
        exit(EXIT_FAILURE);
    }

    int interactive = 0; // 0 if batch, 1 if interative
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