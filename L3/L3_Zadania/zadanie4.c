#define _GNU_SOURCE

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <errno.h>
#define MAX 500
#define ERR(source) (perror(source), fprintf(stderr, "%s:%d\n", __FILE__, __LINE__), exit(EXIT_FAILURE))

void usage(){
    printf("./program count1 count2");
    exit(EXIT_FAILURE);
}

typedef struct{
    int *active;
    int *products;
    pthread_mutex_t* mut;
} args;


void cleanup(void* mut){
    args* args = mut;
    pthread_mutex_lock(args->mut);
    (*args->active)--;
    pthread_mutex_unlock(args->mut);
}

void* worker(void* args1){
    args* ar = args1;

    pthread_mutex_lock(ar->mut);

    (*ar->active)++;

    pthread_mutex_unlock(ar->mut);
    pthread_cleanup_push(cleanup,ar);

    while(1){

            pthread_mutex_lock(ar->mut);

             (*ar->products)++;

             pthread_mutex_unlock(ar->mut);
            sleep(1);
    }
    pthread_cleanup_pop(1);

    return NULL;
}

    int main(int argc, char** argv) {
    if (argc != 2) {
        usage();
    }

    int k = strtol(argv[1], NULL, 10);

    if (k <= 0 || k > MAX) {
        usage();
    }

    int active = 0;
    int products = 0;

    pthread_mutex_t mut;
    pthread_mutex_init(&mut, NULL);

    pthread_t threads[MAX];

    args a;
    a.active = &active;
    a.products = &products;
    a.mut = &mut;

    // Tworzenie wątków
    for (int i = 0; i < k; i++) {
        int A = pthread_create(&threads[i], NULL, worker, &a);

        if (A != 0) {
            errno = A;
            ERR("pthread_create");
        }
    }

    // Anulowanie wątków
    for (int i = 0; i < k; i++) {
        sleep(2);

        int A = pthread_cancel(threads[i]);

        if (A != 0) {
            errno = A;
            ERR("pthread_cancel");
        }

        void* res;

        A = pthread_join(threads[i], &res);

        if (A != 0) {
            errno = A;
            ERR("pthread_join");
        }

        if (res == PTHREAD_CANCELED) {
            printf("Worker %d canceled\n", i);
        }

        pthread_mutex_lock(&mut);

        printf("Active: %d\n", active);
        printf("Products: %d\n\n", products);

        pthread_mutex_unlock(&mut);
    }

    pthread_mutex_destroy(&mut);

    printf("Factory closed\n");

    return EXIT_SUCCESS;
}

