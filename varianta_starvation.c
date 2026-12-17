#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <sys/time.h>
#include <errno.h>

#define NR_MASINI 50
#define W 7

typedef struct {
    int id;
    char sens;
    int greutate;

    sem_t semafor;
    int asteapta;
    int admisa;
} Masina;

Masina masini[NR_MASINI];

sem_t mutex;

int sens_pod = 0;
int greutate_pod = 0;
int masini_pod = 0;

struct timeval start;

// 0 = pod liber
// 1 = N
// 2 = S

int converteste_sens(char sens) {
    return (sens == 'N') ? 1 : 2;
}

void wait_sem(sem_t *s) {
    while (sem_wait(s) == -1) {
        if (errno != EINTR) {
            perror("sem_wait");
            exit(EXIT_FAILURE);
        }
    }
}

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

// Decide ce masini pot intra pe pod.
void dispecerizare() {

    int sens_cautat = sens_pod;

    // Daca podul este liber, alegem prima masina care asteapta.
    if (sens_pod == 0) {

        for (int i = 0; i < NR_MASINI; i++) {

            if (masini[i].asteapta) {
                sens_cautat = converteste_sens(masini[i].sens);
                break;
            }
        }
    }

    if (sens_cautat == 0) {
        return;
    }

    // Cautam masini care pot intra in sensul ales.
    // Nu folosim FIFO strict: o masina usoara poate
    // intra inaintea uneia grele.

    for (int i = 0; i < NR_MASINI; i++) {

        Masina *m = &masini[i];

        if (!m->asteapta) {
            continue;
        }

        if (converteste_sens(m->sens) != sens_cautat) {
            continue;
        }

        if (greutate_pod + m->greutate > W) {
            continue;
        }

        // Rezervam locul pe pod.
        if (sens_pod == 0) {
            sens_pod = sens_cautat;
        }

        greutate_pod += m->greutate;
        masini_pod++;

        m->asteapta = 0;
        m->admisa = 1;

        log_event(m, "ENTER");

        // Trezim exclusiv masina admisa.
        sem_post(&m->semafor);
    }
}

void *masina_thread(void *arg) {

    Masina *m = (Masina *)arg;

    wait_sem(&mutex);

    // Masina solicita accesul.
    log_event(m, "REQ");

    m->asteapta = 1;

    // Incercam sa acordam accesul.
    dispecerizare();

    sem_post(&mutex);

    // Daca nu a fost admisa, asteapta.
    wait_sem(&m->semafor);

    // Traversarea podului.
    usleep(100000 + (m->id % 5) * 50000);

    wait_sem(&mutex);

    // Masina paraseste podul.
    greutate_pod -= m->greutate;
    masini_pod--;

    log_event(m, "EXIT");

    // Daca podul s-a eliberat complet, resetam sensul.
    if (masini_pod == 0) {
        sens_pod = 0;
    }

    // Incercam sa acordam acces altor masini.
    dispecerizare();

    sem_post(&mutex);

    return NULL;
}

int main() {

    pthread_t fire[NR_MASINI];

    gettimeofday(&start, NULL);

    sem_init(&mutex, 0, 1);

    // Initializam masinile si semafoarele individuale.
    for (int i = 0; i < NR_MASINI; i++) {

        masini[i].id = i;
        masini[i].sens = (i % 3 == 0) ? 'S' : 'N';
        masini[i].greutate = 1 + (i % 3);

        masini[i].asteapta = 0;
        masini[i].admisa = 0;

        sem_init(&masini[i].semafor, 0, 0);
    }

    // Golim log-ul anterior.
    FILE *f = fopen("log.txt", "w");

    if (f == NULL) {
        perror("log.txt");
        return 1;
    }

    fclose(f);

    // Cream thread-urile.
    for (int i = 0; i < NR_MASINI; i++) {

        if (pthread_create(&fire[i], NULL,
                           masina_thread, &masini[i]) != 0) {

            perror("pthread_create");
            return 1;
        }

        usleep(10000);
    }

    // Asteptam terminarea tuturor masinilor.
    for (int i = 0; i < NR_MASINI; i++) {
        pthread_join(fire[i], NULL);
    }

    // Eliberam resursele.
    for (int i = 0; i < NR_MASINI; i++) {
        sem_destroy(&masini[i].semafor);
    }

    sem_destroy(&mutex);

    printf("Simularea s-a terminat!\n");
    printf("Verifica fisierul log.txt\n");

    return 0;
} 