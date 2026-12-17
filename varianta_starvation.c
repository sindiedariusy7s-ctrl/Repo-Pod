#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>
#include <sys/time.h>

#define W 7
#define NR_MASINI 50

typedef struct {
    int id;
    char sens;
    int greutate;
} Masina;

sem_t protectie;
sem_t asteptare[NR_MASINI];

int sens_pod = 0;
int greutate_pod = 0;
int masini_pod = 0;

struct timeval start;
Pai
long long timestamp_us() {
    struct timeval acum;
    gettimeofday(&acum, NULL);

    return (acum.tv_sec - start.tv_sec) * 1000000LL
         + (acum.tv_usec - start.tv_usec);
}

void log_event(Masina *m, const char *eveniment) {
    FILE *f = fopen("log.txt", "a");

    if (f == NULL) {
        perror("Eroare log");
        exit(EXIT_FAILURE);
    }

    fprintf(f, "%lld %d %c %d NORM %s %d\n",
            timestamp_us(),
            m->id,
            m->sens,
            m->greutate,
            eveniment,
            greutate_pod);

    fclose(f);
}

void *masina(void *arg) {
    Masina *m = (Masina *)arg;

    sem_wait(&protectie);

    log_event(m, "REQ");

    while (
        (sens_pod != 0 && sens_pod != m->sens) ||
        (greutate_pod + m->greutate > W)
    ) {
        sem_post(&protectie);

        sem_wait(&asteptare[m->id]);

        sem_wait(&protectie);
    }

    if (sens_pod == 0) {
        sens_pod = m->sens;
    }

    greutate_pod += m->greutate;
    masini_pod++;

    log_event(m, "ENTER");

    sem_post(&protectie);

    usleep(100000 + rand() % 200000);

    sem_wait(&protectie);

    greutate_pod -= m->greutate;
    masini_pod--;

    if (masini_pod == 0) {
        sens_pod = 0;

        for (int i = 0; i < NR_MASINI; i++) {
            sem_post(&asteptare[i]);
        }
    }

    log_event(m, "EXIT");

    sem_post(&protectie);

    return NULL;
}

int main() {
    pthread_t fire[NR_MASINI];
    Masina masini[NR_MASINI];

    gettimeofday(&start, NULL);

    srand(time(NULL));

    sem_init(&protectie, 0, 1);

    for (int i = 0; i < NR_MASINI; i++) {
        sem_init(&asteptare[i], 0, 0);
    }

    FILE *f = fopen("log.txt", "w");

    if (f != NULL) {
        fclose(f);
    }

    for (int i = 0; i < NR_MASINI; i++) {
        masini[i].id = i;
        masini[i].sens = (rand() % 2 == 0) ? 'N' : 'S';
        masini[i].greutate = 1 + rand() % 3;

        pthread_create(&fire[i], NULL, masina, &masini[i]);

        usleep(10000);
    }

    for (int i = 0; i < NR_MASINI; i++) {
        pthread_join(fire[i], NULL);
    }

    sem_destroy(&protectie);

    for (int i = 0; i < NR_MASINI; i++) {
        sem_destroy(&asteptare[i]);
    }

    printf("Simularea s-a terminat. Verifica log.txt\n");

    return 0;
}