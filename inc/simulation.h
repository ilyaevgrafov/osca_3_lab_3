#ifndef SIMULATION_H
#define SIMULATION_H

#include <stdint.h>
#include <sys/types.h>

typedef struct {
    uint64_t rounds;
    uint64_t matches;
    unsigned int seed;
    pid_t tid;
} ThreadData;

void *run_simulation(void *data);

#endif
