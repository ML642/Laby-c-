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

    int *finished;
    int *curr;
    pthread_mutex_t* mut;
    sigset_t *mask;
    unsigned int seed;
    int *tab;
    int k;
} args1;

void* worker(void* args2){
    args1* ar =(args1*) args2;
    int sig;
    while (1) {
        sigwait(ar->mask, &sig);

        if (sig == SIGINT) {
            pthread_mutex_lock(ar->mut);
            if((*ar->curr > 0)){
            int pos;
            do {
                pos = rand_r(&ar->seed) % ar->k;
            } while (ar->tab[pos] == -1);
                                                        
            ar->tab[pos] = -1;
            (*ar->curr)--;
            printf("%d\n", *ar->curr);
            }
            pthread_mutex_unlock(ar->mut);
        }

        if (sig == SIGQUIT) {
            pthread_mutex_lock(ar->mut);
            *ar->finished = 1;
            pthread_mutex_unlock(ar->mut);
            return NULL;
        }
    }
}

int main(int argc,char** argv){
    
    if(argc < 2){
        usage();
        return 0;
    }

    int k = strtol(argv[1],NULL,10);

    int counter = k;
    int finished = 0;

    int tab[1000] ={0};
    for(int i = 0 ; i <  k;i++ ){
        tab[i] = i;
    }
    pthread_mutex_t mut;

    pthread_mutex_init(&mut,NULL);


    sigset_t mask,oldmask;
    
    sigemptyset(&mask);

    sigaddset(&mask, SIGQUIT);

    sigaddset(&mask,SIGINT);

    pthread_sigmask(SIG_BLOCK,&mask,&oldmask);


    pthread_t a;

    args1 b;
    b.curr  = &counter;
    b.mut = &mut;
    b.mask = &mask;
    b.finished = &finished;
    b.tab = tab;
    b.seed = rand();
    b.k = k;
    pthread_create(&a, NULL , worker, &b);


    while(1){
        pthread_mutex_lock(&mut);

        if(finished == 1){
            pthread_mutex_unlock(&mut);
            break;
        }
        pthread_mutex_unlock(&mut);



        pthread_mutex_lock(&mut);
        for(int i  = 0 ; i < k ; i++){
           if(tab[i] != -1){
            printf("%d ", tab[i]);
           }
        }
        printf("\n");
        // if(*b.curr == 0){
        //     pthread_mutex_unlock(&mut);

        //     break;
        // }
        pthread_mutex_unlock(&mut);

        sleep(1);
    }

    pthread_join(a, NULL);

    printf("Final counter: %d\n", counter);

    pthread_mutex_destroy(&mut);


}

