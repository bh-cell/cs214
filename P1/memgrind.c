#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/time.h>
#include "mymalloc.h"

#define WORKAMOUNT 50
#define OBJECTNUM 120
#define MEMLENGTH 4096

int 
main (int argc, char **argv)
{
    struct timeval start, end;
    double seconds, microseconds;

    // Record the start time  
    if (gettimeofday(&start, NULL) < 0) {
        perror("gettimeofday");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < WORKAMOUNT; i++) {

        // task 1
        for(int j = 0; j < OBJECTNUM; j++) { 
            int *p = malloc(sizeof(char));
            free(p);
        }

        // task 2
        char* q[OBJECTNUM]; 
        for(int j = 0; j < OBJECTNUM; j++) { 
            q[j] = malloc(sizeof(char));
        }

        for(int j = 0; j < OBJECTNUM; j++) { 
            free(q[j]);
        }

        // task 3
        char* l[OBJECTNUM];
        int index = 0;

        for (int k = 0; k < OBJECTNUM; k++) {
            if (rand() % 2 == 0) {
                if (index < OBJECTNUM) {
                    l[index] = malloc(sizeof(char));
                    index++;
                }
            } 
            else {
                if (index > 0) {
                    int rIndex = rand() % index;
                    free(l[rIndex]);
                    l[rIndex] = l[index-1];
                    l[index-1] = NULL;
                    index--;
                }
            }
        }

        for (int m = 0; m < index; m++) {
            free(l[m]);
        }

        // task 4
        int* z[OBJECTNUM];
        for (int n = 0; n < OBJECTNUM; n++) {
            int r1 = rand() % (n + 1);
            int r2 = rand();
            z[n] = malloc(sizeof(int));
            if(r2 % 2 == 0) {
                *(z[n]) = r1;
            }
            else {
                *(z[n]) = r1*n;
            }
        }

        int weird_sum = 0;
        for (int n = 0; n < OBJECTNUM; n++) {
            int r3 = rand();
            if(r3 % 2 == 0) weird_sum += *(z[n]);
            else if (r3 % 3 == 0) {
                weird_sum -= *(z[n]);
                free(z[n]);
                z[n] = malloc(r3 % 16);
            }
            else {
                free(z[n]);
                z[n] = malloc(sizeof(int) * (r3 % 100));
                if(z[n] != NULL) {
                    free(z[n]);
                    z[n] = NULL;
                }
            }
        }

        for(int n = 0; n < OBJECTNUM; n++) {
            if(z[n] != NULL) { 
                free(z[n]);
                z[n] = NULL;
            }
        }

        // task 5
    }

    // Record the end time
    if (gettimeofday(&end, NULL) < 0) {
        perror("gettimeofday");
        exit(EXIT_FAILURE);
    }

    seconds  = end.tv_sec - start.tv_sec;
    microseconds = end.tv_usec - start.tv_usec;

    if (microseconds < 0) {
        seconds--;
        microseconds += 1000000;
    }

    printf("Average Time Per Workload: %f seconds, %f microseconds\n", seconds/WORKAMOUNT, microseconds/WORKAMOUNT);

    return EXIT_SUCCESS;
}