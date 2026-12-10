#ifndef CHECK_H
#define CHECK_H

#include <stdio.h>
#include <stdlib.h>

static int checks;
#define CHECK(c) do {                                                   \
        if (!(c)) {                                                     \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);         \
            exit(1);                                                    \
        }                                                               \
        checks++;                                                       \
    } while (0)
#define DONE(name) do { printf("%s: %d checks OK\n", name, checks); return 0; } while (0)

#endif
