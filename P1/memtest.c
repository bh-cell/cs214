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


void test_1(void);
void test_2(void);
void test_3(void);
void test_4(void);
void test_5(void);
void test_6(void);
void test_7(void);
void test_8(void);

int 
main (int argc, char **argv)
{
	int test = 0;

	if(argv[1] != NULL) {
		test = atoi(argv[1]);
	} 
	switch (test){
		case 1: 
			test_1();
			break;
		case 2:
			test_2();
			break;
		case 3:
			test_3();
			break;
		case 4:
			test_4();
			break;
		case 5: 
			test_5();
			break;
		case 6:
			test_6();
			break;
		case 7:
			test_7();
			break;
		case 8:
			test_8();
			break;
		default:
			printf("Please specify a number 1-8 for a specific test case or 6 for leakymemtest!\n");

	}
	
	return EXIT_SUCCESS;
}

void test_1() {
	char *f = malloc(100);
	free(f);
	char *g = malloc(100);
	if (f != g) printf("Free did not deallocate correctly\n");
	else printf("Free deallocated correctly\n");
	free(g);
}

void test_2() {
	int x;
	free(&x); // "free: Inappropriate pointer (memtest.c:78)" due to address not from malloc()
}

void test_3() {
	int *l = malloc(sizeof(int)*2);
	free(l + 1); // "free: Inappropriate pointer (memtest.c:83)" due to address not at start of a chunk
}

void test_4() {
	int *p = malloc(sizeof(int)*100);
	int *q = p;
	free(p);
	free(q); // "free: Inappropriate pointer (memtest.c:90)" due to double free
}

void test_5() {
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
}

void test_6() {

	char *obj[OBJECTS];
	int errors = 0;

	// fill memory with objects
	for (int i = 0; i < OBJECTS; i++) {
		obj[i] = malloc (OBJSIZE);
		if (obj[i] == NULL) {
		    printf ("Unable to allocate object %d\n", i);
		    exit (EXIT_FAILURE);
		}
	}

	// fill each object with distinct bytes
	for (int i = 0; i < OBJECTS; i++) {
		memset (obj[i], i, OBJSIZE);
	}

	// check that all objects contain the correct bytes
	for (int i = 0; i < OBJECTS; i++) {
		for (int j = 0; j < OBJSIZE; j++) {
			if (obj[i][j] != i) {
				errors++;
				printf ("Object %d byte %d incorrect: %d\n", i, j, obj[i][j]);
			}
		}
	}

	// on/off depending on LEAK macro
	if (!LEAK) {
	    for (int i = 0; i < OBJECTS; i++) {
			free (obj[i]);
	    }

	}

	printf("%d incorrect bytes\n", errors);
}


void test_7() {

	const int SIZE = 1024;

	char *obj1 = malloc(SIZE);
	char *obj2 = malloc(SIZE);
	char *obj3 = malloc(SIZE);
	char *obj4 = malloc(SIZE); // malloc: Unable to allocate 1024 bytes (memtest.c:158)

	free(obj1);
	free(obj2);
	free(obj3);
	// obj 4 should not get allocated, so no need to free memory;

	if (obj4 == NULL) printf("successful: malloc returns NULL.\n");
	else printf("unsuccessful: malloc doesn't return NULL.\n");
	
}

void test_8() {
	int *a = malloc(MEMSIZE/4 - HEADERSIZE);
	int *b = malloc(MEMSIZE/4 - HEADERSIZE);
	int *c = malloc(MEMSIZE/4 - HEADERSIZE);
	int *d = malloc(MEMSIZE/4 - HEADERSIZE);
	free(c);
	free(d);
	int *e = malloc(MEMSIZE/2 - HEADERSIZE);
	if(e != NULL) { 
		printf("Coalescing works!\n");
		free(e);
	}
	else printf("Coalesce fails\n");

	free(a);
	free(b);
}
