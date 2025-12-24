# lotsa.c

Lotsa is a simple C library for executing lots of operations spread over any 
number of threads.

## Example

Here we perform 1,000,000 operations spread over 4 threads.

```c
#include <stdatomic.h>
#include <stdio.h>
#include "lotsa.h"

static void op(int i, int t, void *udata) {
    atomic_int *total = udata;
    atomic_fetch_add(total, 1);
}

int main(void) {
    atomic_int total = 0;
    lotsa(1000000, 4, op, &total);
    printf("%d\n", atomic_load(&total));
    return 0;
}
// Output: 1000000
```

To output some benchmarking results, set the `lotsa_output` prior to calling 
`lotsa`.

```c
lotsa_output(1);
lotsa(1000000, 4, op, &total);
```

Prints:

```
1,000,000 ops over 4 threads in 0.035 secs, 28,906,746 ops/sec, 35 ns/op
```
