#include "simulation.h"

#include <inttypes.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <errno.h>

#define BASE_SEED 1U
#define SEED_STEP 1000000000U

static bool parse_positive_uint64_t(const char *text, uint64_t *result) {
    if (*text < '0' || *text > '9') {
        return false;
    }

    errno = 0;
    char *end;
    uintmax_t value = strtoumax(text, &end, 10);

    // Проверка переполнения, нециферных символов, нулевых значений

    if (
        errno == ERANGE || *end != '\0' ||
        value == 0 || value > UINT64_MAX
    ) {
        return false;
    }

    *result = (uint64_t)value;
    return true;
}

static double seconds_between(
    const struct timespec *start,
    const struct timespec *end
) {
    return (double)(end->tv_sec - start->tv_sec) +
           (double)(end->tv_nsec - start->tv_nsec) / 1e9;
}

static void join_threads_or_exit(pthread_t *threads, size_t count) {
    for (size_t i = 0; i < count; ++i) {
        int err = pthread_join(threads[i], NULL);
        if (err != 0) {
            fprintf(
                stderr, 
                "pthread_join (worker thread %zu): %s\n",
                i + 1, 
                strerror(err)
            );
            exit(1);
        }
    }
}

static void print_results(
    const ThreadData *thread_data, 
    size_t thread_count,
    uint64_t rounds, 
    double elapsed
) {
    uint64_t matches = 0;
    for (size_t i = 0; i < thread_count; ++i) {
        matches += thread_data[i].matches;
    }

    printf("PID: %ld\n", (long)getpid());
    printf("Количество потоков: %zu\n", thread_count);
    printf("Количество экспериментов: %" PRIu64 "\n", rounds);
    printf("Количество совпадений: %" PRIu64 "\n", matches);
    printf("Вероятность совпадения: %.6lf\n", (double)matches / (double)rounds);
    printf("Ожидаемая вероятность: %.6lf (3/51)\n", 3.0 / 51.0);
    printf("Затраченное время: %.6lf с\n", elapsed);
    puts("Результаты по потокам:");
    for (size_t i = 0; i < thread_count; ++i) {
        printf(
            "  %s %zu: TID=%ld, экспериментов=%" PRIu64
            ", совпадений=%" PRIu64 "\n",
            i == 0 ? "главный поток" : "рабочий поток",
            i == 0 ? 0 : i,
            (long)thread_data[i].tid,
            thread_data[i].rounds,
            thread_data[i].matches
        );
    }
}

int main(int argc, char **argv) {

    // Считывание аргументов

    if (
        argc != 5 ||
        strcmp(argv[1], "--threads") != 0 ||
        strcmp(argv[3], "--rounds") != 0
    ) {
        fprintf(stderr, "Expected --threads N --rounds N.\n");
        return 1;
    }

    uint64_t requested_thread_count;
    uint64_t rounds;
    if (!parse_positive_uint64_t(argv[2], &requested_thread_count) ||
        !parse_positive_uint64_t(argv[4], &rounds)) {
        fprintf(
            stderr, 
            "Thread and round counts must be positive integers.\n"
        );
        return 1;
    }
    if (requested_thread_count > SIZE_MAX) {
        fprintf(stderr, "Thread count is too large.\n");
        return 1;
    }

    size_t thread_count = (size_t)requested_thread_count;

    // Если потоков больше, чем раундов,
    // Потоков становится столько же, сколько и раундов

    if ((uint64_t)thread_count > rounds) {
        thread_count = (size_t)rounds;
    }

    // Выделение структур данных для потоков

    ThreadData *thread_data = calloc(thread_count, sizeof(ThreadData));
    if (thread_data == NULL) {
        perror("calloc (thread_data)");
        return 1;
    }

    // Выделение идентификаторов рабочих потоков

    pthread_t *threads = NULL;
    if (thread_count > 1) {
        threads = calloc(thread_count - 1, sizeof(*threads));
        if (threads == NULL) {
            perror("calloc (threads)");
            free(thread_data);
            return 1;
        }
    }

    // Распределение количества экспериментов между потоками
    // настолько равномерно, насколько это возможно

    const uint64_t each = rounds / thread_count;
    const uint64_t remainder = rounds % thread_count;
    for (size_t i = 0; i < thread_count; ++i) {
        thread_data[i].rounds = each + ((uint64_t)i < remainder ? 1 : 0);
        thread_data[i].seed = BASE_SEED + (unsigned int)i * SEED_STEP;
    }

    // Установка времени "начала" выполнения программы

    struct timespec start, end;
    if (clock_gettime(CLOCK_MONOTONIC, &start) == -1) {
        perror("clock_gettime (start)");
        free(threads);
        free(thread_data);
        return 1;
    }

    // Создание и запуск экспериментов в рабочих потоках

    for (size_t i = 1; i < thread_count; ++i) {
        int err = pthread_create(
            &threads[i - 1], 
            NULL, 
            run_simulation,
            &thread_data[i]
        );
        if (err != 0) {
            fprintf(
                stderr, 
                "pthread_create (worker thread %zu): %s\n",
                i, 
                strerror(err)
            );
            return 1;
        }
    }

    // Запуск экспериментов в текущем потоке

    run_simulation(&thread_data[0]);

    // Ожидание завершения работы рабочих потоков

    join_threads_or_exit(threads, thread_count - 1);

    // Подсчет времени окончания экспериментов во всех потоках

    if (clock_gettime(CLOCK_MONOTONIC, &end) == -1) {
        perror("clock_gettime (end)");
        free(threads);
        free(thread_data);
        return 1;
    }

    // Вывод результатов

    print_results(
        thread_data, 
        thread_count, 
        rounds,
        seconds_between(&start, &end)
    );

    free(threads);
    free(thread_data);
    return 0;
}
