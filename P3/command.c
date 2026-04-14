#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "command.h"

void pipeline_free(Pipeline *pl) {
    if (pl == NULL) return;

    for (int i = 0; i < pl->num_commands; i++) {
        Command current_cmd = pl->commands[i];
        if (current_cmd.argv != NULL) {
            for (int j = 0; current_cmd.argv[j] != NULL; j++) {
                free(current_cmd.argv[j]);
            }
            free(current_cmd.argv);
        }
        free(current_cmd.input_file);
        free(current_cmd.output_file);
    }

    free(pl->commands);
}