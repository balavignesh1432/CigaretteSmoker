#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdlib.h>
#include <unistd.h>

// Semaphores
sem_t agentSem;
sem_t tobacco, paper, match;
sem_t smokerTobacco, smokerPaper, smokerMatch;

// Flags for ingredient availability (protected by mutex)
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
int haveTobacco = 0, havePaper = 0, haveMatch = 0;

// -------------------- Agent Thread Function ------------------------
void *agent(void *arg) {
    while (1) {
        sem_wait(&agentSem);   // Agent waits until smoker signals smoking done

        int choice = rand() % 3;
        
        // Place two random ingredients on the table (Three combinations)
        switch (choice) {
            case 0:
                printf("\nAgent places Tobacco + Paper\n");
                sem_post(&tobacco);
                sem_post(&paper);
                break;
            case 1:
                printf("\nAgent places Paper + Match\n");
                sem_post(&paper);
                sem_post(&match);
                break;
            case 2:
                printf("\nAgent places Tobacco + Match\n");
                sem_post(&tobacco);
                sem_post(&match);
                break;
        }
        sleep(1);
    }
}

// -------------------- Pusher Threads ------------------------
// These detect which smoker should be signaled depending on items.

void *pusherTobacco(void *arg) {
    while (1) {
        sem_wait(&tobacco);

        pthread_mutex_lock(&mutex);
        if (havePaper) {
            havePaper = 0;
            sem_post(&smokerMatch);
        } else if (haveMatch) {
            haveMatch = 0;
            sem_post(&smokerPaper);
        } else {
            haveTobacco = 1;
        }
        pthread_mutex_unlock(&mutex);
    }
}

void *pusherPaper(void *arg) {
    while (1) {
        sem_wait(&paper);

        pthread_mutex_lock(&mutex);
        if (haveTobacco) {
            haveTobacco = 0;
            sem_post(&smokerMatch);
        } else if (haveMatch) {
            haveMatch = 0;
            sem_post(&smokerTobacco);
        } else {
            havePaper = 1;
        }
        pthread_mutex_unlock(&mutex);
    }
}

void *pusherMatch(void *arg) {
    while (1) {
        sem_wait(&match);

        pthread_mutex_lock(&mutex);
        if (haveTobacco) {
            haveTobacco = 0;
            sem_post(&smokerPaper);
        } else if (havePaper) {
            havePaper = 0;
            sem_post(&smokerTobacco);
        } else {
            haveMatch = 1;
        }
        pthread_mutex_unlock(&mutex);
    }
}

// -------------------- Smoker Threads ------------------------

void *smokerWithTobacco(void *arg) {
    while (1) {
        sem_wait(&smokerTobacco);
        printf("Smoker with Tobacco rolls and smokes...\n");
        sleep(2);
        sem_post(&agentSem);
    }
}

void *smokerWithPaper(void *arg) {
    while (1) {
        sem_wait(&smokerPaper);
        printf("Smoker with Paper rolls and smokes...\n");
        sleep(2);
        sem_post(&agentSem);
    }
}

void *smokerWithMatch(void *arg) {
    while (1) {
        sem_wait(&smokerMatch);
        printf("Smoker with Matches rolls and smokes...\n");
        sleep(2);
        sem_post(&agentSem);
    }
}

// -------------------- Main Program ------------------------

int main() {
    pthread_t agentThread, pushers[3], smokers[3];

    // Initialize semaphores
    sem_init(&agentSem, 0, 1);
    sem_init(&tobacco, 0, 0);
    sem_init(&paper, 0, 0);
    sem_init(&match, 0, 0);

    sem_init(&smokerTobacco, 0, 0);
    sem_init(&smokerPaper, 0, 0);
    sem_init(&smokerMatch, 0, 0);

    // Create threads
    pthread_create(&agentThread, NULL, agent, NULL);

    pthread_create(&pushers[0], NULL, pusherTobacco, NULL);
    pthread_create(&pushers[1], NULL, pusherPaper, NULL);
    pthread_create(&pushers[2], NULL, pusherMatch, NULL);

    pthread_create(&smokers[0], NULL, smokerWithTobacco, NULL);
    pthread_create(&smokers[1], NULL, smokerWithPaper, NULL);
    pthread_create(&smokers[2], NULL, smokerWithMatch, NULL);

    // Join threads (optional, program runs forever)
    pthread_join(agentThread, NULL);

    return 0;
}
