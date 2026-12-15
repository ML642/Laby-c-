#define _GNU_SOURCE

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <errno.h>
#include <time.h>
#define MAX 500
#define ERR(source) (perror(source), fprintf(stderr, "%s:%d\n", __FILE__, __LINE__), exit(EXIT_FAILURE))

void usage(){
    fprintf(stderr, "Usage: ./program N M (8 <= N <= 256, 1 <= M <= 16)\n");
    exit(EXIT_FAILURE);
}

void shuffle(int *shop, int n){
    for (int i = n - 1; i > 0; i--){
        int j = rand() % (i + 1);
        int temp = shop[i];
        shop[i] = shop[j];
        shop[j] = temp;
    }
}



typedef struct {
    pthread_mutex_t* mut;
    pthread_t td;

    unsigned int seed;
    int *tab;
    int n;
    int *finished;

    int id;
    int* winners;
    pthread_mutex_t* mut_finished;
    int* end;

} arguments;

typedef struct{
    int* finished;
    pthread_mutex_t* mut;
    pthread_mutex_t* shelf_mutexes;
    int* tab;
    int n;
    arguments* workers;
    int m;
    unsigned int seed;
} aggg;

void* sig_worker(void* argg){
    aggg* ar = argg;

    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGINT);
    sigaddset(&mask, SIGALRM);
    sigaddset(&mask, SIGUSR1);
    sigaddset(&mask, SIGUSR2);

    int canceled[16] = {0};
    int left = ar->m;
    alarm(1);

    while(1){
        int signo;
        int err = sigwait(&mask, &signo);
        if(err != 0){
            errno = err;
            ERR("sigwait");
        }

        if(signo == SIGINT){
            pthread_mutex_lock(ar->mut);
            *ar->finished = 1;
            pthread_mutex_unlock(ar->mut);
            break;
        }

        if(signo == SIGALRM || signo == SIGUSR1){
            for(int i = ar->n - 1; i >= 0; i--)
                pthread_mutex_lock(&ar->shelf_mutexes[i]);

            if(signo == SIGALRM){
                printf("Shop: ");
                for(int i = 0; i < ar->n; i++)
                    printf("%d ", ar->tab[i]);
                printf("\n");
                fflush(stdout);
            }else{
                shuffle(ar->tab, ar->n);
            }

            for(int i = 0; i < ar->n; i++)
                pthread_mutex_unlock(&ar->shelf_mutexes[i]);

            if(signo == SIGALRM)
                alarm(1);
        }

        if(signo == SIGUSR2){
            int chosen;
            do{
                chosen = rand_r(&ar->seed) % ar->m;
            }while(canceled[chosen]);

            err = pthread_cancel(ar->workers[chosen].td);
            if(err != 0){
                errno = err;
                ERR("pthread_cancel");
            }
            canceled[chosen] = 1;
            left--;
            printf("Worker %d canceled\n", chosen + 1);
            if(left == 0)
                break;
        }
    }

    alarm(0);
    return NULL;

}

void* worker(void* arg){
    arguments* ar = arg;

    //printf("Worker %d : Reporting for the night shift!\n" , ar->id);

    printf("Worker %d: Reporting for the night shift!\n", ar->id);
    while(1){
        pthread_mutex_lock(ar->mut_finished);
        if(*ar->finished == 1){
            pthread_mutex_unlock(ar->mut_finished);
            return NULL;
        }
        pthread_mutex_unlock(ar->mut_finished);

        int rand1=0,rand2=0;
        while(rand1 == rand2){
            rand1 = rand_r(&ar->seed) % ar->n;
            rand2 = rand_r(&ar->seed) % ar->n;
        }
        usleep(100 * 1000);
        if(rand1 < rand2){
            int temp = rand1;
            rand1 = rand2;
            rand2 = temp;
        }

        pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, NULL);
        pthread_mutex_lock(&ar->mut[rand1]);
        
        pthread_mutex_lock(&ar->mut[rand2]);


        if(ar->tab[rand1] < ar->tab[rand2]){
                int temp = ar->tab[rand1];
                ar->tab[rand1] = ar->tab[rand2];
                ar->tab[rand2] = temp;   
                usleep(50 * 1000);
        }
         
        pthread_mutex_unlock(&ar->mut[rand2]);
        pthread_mutex_unlock(&ar->mut[rand1]);
        pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);
    }

    return NULL;
}

int main(int argc,char** argv){
    if(argc != 3){
        usage();
    }

    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGINT);
    sigaddset(&mask, SIGALRM);
    sigaddset(&mask, SIGUSR1);
    sigaddset(&mask, SIGUSR2);

    int err = pthread_sigmask(SIG_BLOCK, &mask, NULL);
    if(err != 0){
        errno = err;
        ERR("pthread_sigmask");
    }



    char *endptr;
    errno = 0;
    long n_value = strtol(argv[1], &endptr, 10);
    if (errno || *argv[1] == '\0' || *endptr != '\0' || n_value < 8 || n_value > 256)
        usage();

    errno = 0;
    long m_value = strtol(argv[2], &endptr, 10);
    if (errno || *argv[2] == '\0' || *endptr != '\0' || m_value < 1 || m_value > 16)
        usage();

    int k = (int)n_value;
    int m = (int)m_value;
    int shop[256];
    pthread_t sig;

    

    pthread_mutex_t shelf_mutexes[256];
    pthread_mutex_t finished_mutex = PTHREAD_MUTEX_INITIALIZER;

    int finished = 0;

    for (int i = 0; i < k; i++){
        shop[i] = i + 1;
        int err = pthread_mutex_init(&shelf_mutexes[i], NULL);
        if (err != 0){
            errno = err;
            ERR("pthread_mutex_init");
        }
    }
    srand((unsigned int)time(NULL));
    shuffle(shop, k);

    arguments arr[MAX];

    for(int i = 0 ; i < m ;i++){
        arr[i] = (arguments){0};
        arr[i].id = i+1;
        arr[i].tab = shop;
        arr[i].n = k;
        arr[i].mut = shelf_mutexes;
        arr[i].seed = (unsigned int)rand();
        arr[i].finished = &finished;
        arr[i].mut_finished = &finished_mutex;

        int err = pthread_create(&arr[i].td,NULL,worker,&arr[i]);
        if (err != 0){
            errno = err;
            ERR("pthread_create");
        }
    }

    aggg sig_struct;
    sig_struct.mut = &finished_mutex;
    sig_struct.finished = &finished;
    sig_struct.shelf_mutexes = shelf_mutexes;
    sig_struct.tab = shop;
    sig_struct.n = k;
    sig_struct.workers = arr;
    sig_struct.m = m;
    sig_struct.seed = (unsigned int)rand();
    err = pthread_create(&sig, NULL, sig_worker, &sig_struct);
    if(err != 0){
        errno = err;
        ERR("pthread_create");
    }

    for(int i =0 ; i < m ; i++){
        int err = pthread_join(arr[i].td,NULL);
        if (err != 0){
            errno = err;
            ERR("pthread_join");
        }
    }

    pthread_join(sig, NULL);
    for (int i = 0; i < k; i++)
        pthread_mutex_destroy(&shelf_mutexes[i]);

    pthread_mutex_destroy(&finished_mutex);
    return 0;
}
