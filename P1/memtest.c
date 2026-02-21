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
	free(&x); // "free: Inappropriate pointer (memtest.c:40)" due to address not from malloc()
}

void test_3() {
	int *l = malloc(sizeof(int)*2);
	free(l + 1); // "free: Inappropriate pointer (memtest.c:44)" due to address not at start of a chunk
}

void test_4() {
	int *p = malloc(sizeof(int)*100);
	int *q = p;
	free(p);
	free(q); // "free: Inappropriate pointer (memtest.c:50)" due to double free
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
