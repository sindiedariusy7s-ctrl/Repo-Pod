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

// Semafor binar pentru protejarea variabilelor comune
sem_t protectie;

// Cate un semafor pentru fiecare masina
sem_t asteptare[NR_MASINI];

// Starea podului
char sens_pod = '\0';
int greutate_pod = 0;
int masini_pod = 0;

struct timeval start;

// Calculeaza timpul trecut de la inceputul simularii, in microsecunde
long long timestamp_us() {
    struct timeval acum;
    gettimeofday(&acum, NULL);

    return (acum.tv_sec - start.tv_sec) * 1000000LL
         + (acum.tv_usec - start.tv_usec);
}

// Scrie un eveniment in log.txt
void log_event(Masina *m, const char *eveniment) {
    FILE *f = fopen("log.txt", "a");

    if (f == NULL) {
        perror("Eroare la deschiderea log.txt");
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

// Functia executata de fiecare fir de executie
void *masina(void *arg) {
    Masina *m = (Masina *)arg;

    sem_wait(&protectie);

    // Masina solicita accesul pe pod
    log_event(m, "REQ");

    // Verifica daca poate intra pe pod
    while (
        (sens_pod != '\0' && sens_pod != m->sens) ||
        (greutate_pod + m->greutate > W)
    ) {
        // Elibereaza accesul la variabilele comune
        sem_post(&protectie);

        // Asteapta sa fie trezita
        sem_wait(&asteptare[m->id]);

        // Reia verificarea
        sem_wait(&protectie);
    }

    // Daca podul este liber, stabileste sensul de circulatie
    if (sens_pod == '\0') {
        sens_pod = m->sens;
    }

    // Masina intra pe pod
    greutate_pod += m->greutate;
    masini_pod++;

    log_event(m, "ENTER");

    sem_post(&protectie);

    // Simuleaza traversarea podului
    usleep(100000 + rand() % 200000);

    sem_wait(&protectie);

    // Masina paraseste podul
    greutate_pod -= m->greutate;
    masini_pod--;

    // Daca podul a devenit liber, trezeste toate masinile
    if (masini_pod == 0) {
        sens_pod = '\0';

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

    // Initializarea semaforului de protectie
    sem_init(&protectie, 0, 1);

    // Initializarea semafoarelor individuale
    for (int i = 0; i < NR_MASINI; i++) {
        sem_init(&asteptare[i], 0, 0);
    }

    // Goleste fisierul de log
    FILE *f = fopen("log.txt", "w");

    if (f != NULL) {
        fclose(f);
    }

    // Creeaza firele de executie
    for (int i = 0; i < NR_MASINI; i++) {
        masini[i].id = i;
        masini[i].sens = (rand() % 2 == 0) ? 'N' : 'S';
        masini[i].greutate = 1 + rand() % 3;

        pthread_create(&fire[i], NULL, masina, &masini[i]);

        // Introduce un mic interval intre solicitarile masinilor
        usleep(10000);
    }

    // Asteapta terminarea tuturor firelor
    for (int i = 0; i < NR_MASINI; i++) {
        pthread_join(fire[i], NULL);
    }

    // Distrugerea semafoarelor
    sem_destroy(&protectie);

    for (int i = 0; i < NR_MASINI; i++) {
        sem_destroy(&asteptare[i]);
    }

    printf("Simularea s-a terminat. Verifica log.txt\n");

    return 0;
}