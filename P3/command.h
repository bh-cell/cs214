#ifndef COMMAND_H
#define COMMAND_H

typedef struct {
    char **argv;
    char *input_file;
    char *output_file;
} Command;


typedef struct {
    Command *commands;
    int num_commands;
} Pipeline;

void pipeline_free(Pipeline *pl);


#endif
