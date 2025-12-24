#ifndef LOTSA_H
#define LOTSA_H

#include <stdbool.h>

void lotsa_output(int fileno);
bool lotsa(int count, int threads, void op(int i, int t, void *ud), void *ud);

#endif
