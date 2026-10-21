#include "simulation.h"

#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>

// Генератор псевдослучайных чисел от 0 до bound без статистического смещения 
static int cutted_rand(unsigned int *seed, unsigned int bound) {

    // Количество значений, возвращаемых функцией rand_t

    const uint64_t range = (uint64_t)RAND_MAX + 1;

    // Количество допустимых для возврата данной функцией значений

    const uint64_t accepted = range - range % bound;
    int rand_value;

    // Отбрасываем недопустимые числа

    do {
        rand_value = rand_r(seed);
    } while (!((uint64_t)rand_value < accepted));

    return rand_value % bound;
}

void *run_simulation(void *data) {
    ThreadData *thread_data = (ThreadData *)data;
    thread_data->tid = gettid();
    uint64_t matches = 0;
    unsigned int seed = thread_data->seed;

    for (uint64_t i = 0; i < thread_data->rounds; ++i) {
        unsigned int first = (unsigned int)cutted_rand(&seed, 52);

        unsigned int second = (unsigned int)cutted_rand(&seed, 51);
        if (second >= first) {
            ++second;
        }

        if (first % 13 == second % 13) {
            ++matches;
        }
    }

    thread_data->matches = matches;

    return NULL;
}
