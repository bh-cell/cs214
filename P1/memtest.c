#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

// Compile with -DREALMALLOC to use the real malloc() instead of mymalloc()
#ifndef REALMALLOC
#include "mymalloc.h"
#endif

// Compile with -DLEAK to leak memory
#ifndef LEAK
#define LEAK 0
#endif

#define MEMSIZE 4096
#define HEADERSIZE 8
#define OBJECTS 64
#define OBJSIZE (MEMSIZE / OBJECTS - HEADERSIZE)

int 
main (int argc, char **argv)
{
	int test = 0;

	if(argv[1] != NULL) {
		test = atoi(argv[1]);
	} 
	switch (test){
		case 1: 
			char *f = malloc(100);
			free(f);
			char *g = malloc(100);
			if (f != g) printf("Free did not deallocate correctly\n");
			else printf("Free deallocated correctly\n");
			free(g);
			break;
		case 2:
			int x;
			free(&x); // "free: Inappropriate pointer (memtest.c:40)" due to address not from malloc()
			break;
		case 3:
			int *l = malloc(sizeof(int)*2);
			free(l + 1); // "free: Inappropriate pointer (memtest.c:44)" due to address not at start of a chunk
			break;
		case 4:
			int *p = malloc(sizeof(int)*100);
			int *q = p;
			free(p);
			free(q); // "free: Inappropriate pointer (memtest.c:50)" due to double free
			break;
		case 5: 
			int *a = malloc(MEMSIZE/4 - HEADERSIZE);
			int *b = malloc(MEMSIZE/4 - HEADERSIZE);
			int *c = malloc(MEMSIZE/4 - HEADERSIZE);
			int *d = malloc(MEMSIZE/4 - HEADERSIZE);
			free(a);
			free(b);
			free(c);
			free(d);
			int *e = malloc(MEMSIZE - HEADERSIZE);
			if(e != NULL) { 
				printf("Coalescing works!\n");
				free(e);
			}
			else printf("Coalesce fails\n");
			break;
		default: 
			char *obj[OBJECTS];
			int i, j, errors = 0;
			
			// fill memory with objects
			for (i = 0; i < OBJECTS; i++) {
				obj[i] = malloc (OBJSIZE);
				if (obj[i] == NULL) {
					printf ("Unable to allocate object %d\n", i);
					exit (EXIT_FAILURE);
				}
			}
			
			// fill each object with distinct bytes
			for (i = 0; i < OBJECTS; i++) {
				memset (obj[i], i, OBJSIZE);
			}
			
			// check that all objects contain the correct bytes
			for (i = 0; i < OBJECTS; i++) {
				for (j = 0; j < OBJSIZE; j++) {
					if (obj[i][j] != i) {
						errors++;
						printf ("Object %d byte %d incorrect: %d\n", i, j, obj[i][j]);
					}
				}
			}

			// free all objects
			if (!LEAK) {
				for (i = 0; i < OBJECTS; i++) {
				free (obj[i]);
				}
			}
			
			printf("%d incorrect bytes\n", errors);
			break;
	}
	
	return EXIT_SUCCESS;
}
