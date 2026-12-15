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
    pthread_t t;
    pthread_mutex_t* mut;
    unsigned int seed;
    int* counter;
    int* checked;

    int* finished;
}arg;

void* sig_worker(void* arg1){
    arg* ar = arg1;
    int a;
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGINT);

    int A = sigwait(&mask, &a);


    if (A != 0) {
        errno = A;
        ERR("sigwait");
    }

    if(a == SIGINT){
        pthread_mutex_lock(ar->mut);

        (*ar->finished) = 1;

        pthread_mutex_unlock(ar->mut);
    }
    return NULL;
}



void* worker(void*args){
    arg* ar = args;

    int M = rand_r(&ar->seed)%99 +2;
    int last_checked = 0;

    while(1){
    
            pthread_mutex_lock(ar->mut);
            if (*ar->finished == 1) {
                pthread_mutex_unlock(ar->mut);
                break;
            }
            if (last_checked != *ar->counter) {

                if (*ar->counter % M == 0) {
                    printf("%d jest podzielne przez %d\n",
                        *ar->counter, M);
                }

                last_checked = *ar->counter;

                (*ar->checked)++;
            }
            pthread_mutex_unlock(ar->mut);

            usleep(1000);
    }
    return NULL;

    // // printf("%d\n",M);
    // pthread_mutex_lock(ar->mut);
    // printf("%d\n",*ar->counter % M);

    // (*ar->checked)++;

    // pthread_mutex_unlock(ar->mut);
}

int main(int argc ,char** argv){

    if(argc < 2){
        usage();
        return 0;
    }

    int k = strtol(argv[1],NULL,10);

    sigset_t mask,oldmask;
    
    sigemptyset(&mask);

    sigaddset(&mask,SIGINT);

    pthread_sigmask(SIG_BLOCK,&mask,&oldmask);

    pthread_t th;

    arg sig;
    



    int counter = 1;
    int checked = 0;
    int finished = 0;
    
    

    arg tab[MAX];
    pthread_mutex_t mut;
    
    pthread_mutex_init(&mut,NULL);

        sig.mut = &mut;
        sig.finished = &finished;
        pthread_create(&th,NULL,sig_worker,&sig);
    
    
    for(int i = 0 ; i < k ;i++){
        
        tab[i].mut = &mut;
        tab[i].seed = rand();
        tab[i].counter = &counter;
        tab[i].checked = &checked;
        tab[i].finished = &finished;
        pthread_create(&tab[i].t,NULL,worker,&tab[i]);
    }

    while(1){
        pthread_mutex_lock(&mut);
        if (finished == 1) {
            pthread_mutex_unlock(&mut);
            usleep(1000);

            break;
        }

        if(checked != k){
            pthread_mutex_unlock(&mut);
            usleep(1000);

            continue;
        }
        else{
            checked = 0;
            counter++;
            pthread_mutex_unlock(&mut);
            usleep(100000);
        }
    }



    for(int i = 0 ; i < k ;i++){
        pthread_join(tab[i].t,NULL);
    }

    pthread_join(th, NULL);
    pthread_mutex_destroy(&mut);
    
    printf("\nKONIEC ZASOBY WYCZySZCZONE\n");
}