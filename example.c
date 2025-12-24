#include <stdatomic.h>
#include <stdio.h>
#include "lotsa.h"

static void add(int i, int t, void *udata) {
    atomic_int *total = udata;
    atomic_fetch_add(total, 1);
}

int main(void) {
    atomic_int total = 0;
    lotsa_output(1);
    lotsa(1000000, 4, add, &total);
    printf("%d\n", atomic_load(&total));
    return 0;
}
