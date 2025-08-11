#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>

volatile int keep_running = 1;

void *stress_cpu(void *arg) {
    while (keep_running) {
        double x = 0;
        for (int i = 0; i < 1000000; i++) {
            x += i * 0.000001;
        }
    }
    return NULL;
}

void print_sensors_temps() {
    FILE *fp = popen("sensors", "r");
    if (!fp) {
        perror("Failed to run sensors command");
        return;
    }
    char line[256];
    printf("=== Temperatures from sensors ===\n");
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (strstr(line, "+") && strstr(line, "°C")) {
            printf("%s", line);
        }
    }
    pclose(fp);
    printf("\n");
}

int main(int argc, char *argv[]) {
    int duration = 30;
    if (argc > 1) {
        duration = atoi(argv[1]);
        if (duration <= 0) duration = 30;
    }

    int cores = sysconf(_SC_NPROCESSORS_ONLN);
    printf("CPU Stress Test and Monitor\n");
    printf("Duration: %d seconds\n", duration);
    printf("Detected CPU cores: %d\n\n", cores);

    pthread_t *threads = malloc(sizeof(pthread_t) * cores);
    if (!threads) {
        perror("malloc");
        return 1;
    }

    for (int i = 0; i < cores; i++) {
        pthread_create(&threads[i], NULL, stress_cpu, NULL);
    }

    int elapsed = 0;
    while (elapsed < duration) {
        print_sensors_temps();
        sleep(5);
        elapsed += 5;
    }

    keep_running = 0;
    for (int i = 0; i < cores; i++) {
        pthread_join(threads[i], NULL);
    }
    free(threads);

    printf("Stress test finished.\n");
    return 0;
}
