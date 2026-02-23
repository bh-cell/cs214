#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/time.h>

#ifndef REALMALLOC
#include "mymalloc.h"
#endif

#define WORKAMOUNT 50
#define OBJECTNUM 120
#define MEMLENGTH 4096

// node for task 5
typedef struct Node {
    int data;
    struct Node *next;
} Node;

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

        // malloc and immediately free 120 one-byte pointers in the list
        for(int j = 0; j < OBJECTNUM; j++) { 
            int *p = malloc(sizeof(char));
            free(p);
        }

        // task 2
        char* q[OBJECTNUM]; 

        // malloc 120 one-byte pointers in the list
        for(int j = 0; j < OBJECTNUM; j++) { 
            q[j] = malloc(sizeof(char));
        }

        // free all 120 one-byte pointers in the list
        for(int j = 0; j < OBJECTNUM; j++) { 
            free(q[j]);
        }

        // task 3
        char* l[OBJECTNUM];
        int index = 0;

        // randomly choose between malloc and free 120 times
        for (int k = 0; k < OBJECTNUM; k++) {
            if (rand() % 2 == 0) {
                // malloc a one byte pointer in the list
                if (index < OBJECTNUM) {
                    l[index] = malloc(sizeof(char));
                    index++;
                }
            } 
            else {
                // free a random pointer in the list if any pointers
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

        // allocate 120 random ints between 0 and n*n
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

        // perform random additions to a sum and arbitrary malloc and free calls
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

        // free the entire array list
        for(int n = 0; n < OBJECTNUM; n++) {
            if(z[n] != NULL) { 
                free(z[n]);
                z[n] = NULL;
            }
        }

        // task 5
        Node *head = NULL;
        Node *curr = NULL;

        // allocating nodes into a linked list
        for (int i = 0; i < OBJECTNUM; i++) {
             Node *new_node = malloc(sizeof(Node));
            if (!new_node) {
                printf("Allocation failed at node %d\n", i);
                exit(EXIT_FAILURE);
            }
            new_node->data = i;
            new_node->next = head;
            head = new_node;
        }

        // reversing the linked list
        Node *prev = NULL;
        curr = head;
        while (curr) {
            Node *next = curr->next;
            curr->next = prev;
            prev = curr;
            curr = next;
        }
        head = prev;

        // frees every other node
        curr = head;
        prev = NULL;
        int list_index = 0;

        while (curr) {
            if (list_index % 2 == 0) {
                Node *to_free = curr;

                if (prev) prev->next = curr->next;
                else head = curr->next;

                curr = curr->next;
                free(to_free);
            } else {
                prev = curr;
                curr = curr->next;
            }

            list_index++;
        }

        // allocates new nodes to the newly freed space
        for (int i = 0; i < (OBJECTNUM/2); i++) {
            Node *temp = malloc(sizeof(Node));
            if (!temp) {
                printf("Reallocation failed at %d\n", i);
                exit(EXIT_FAILURE);
            }
            temp->data = i;
            free(temp);
        }

        // frees all allocated memory
        curr = head;
        list_index = 0;
        while (curr) {
            Node *next = curr->next;
            free(curr);
            curr = next;
            list_index++;
        }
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