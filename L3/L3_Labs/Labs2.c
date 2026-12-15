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

}argumets;


void* sig_worker(void* args){
    sigset_t mask;
    
    sigemptyset(&mask);

    sigaddset(&mask,SIGINT);
   
    while(1){
        int new;
        sigwait(&mask,&new);
        
       if (new == SIGINT) {
            *(int*)args = 1;
            return NULL;
        }

    }
}


void* worker(void* arg){
    argumets* ar = arg;

    pthread_mutex_lock(&ar->mut[0]);
    ar->tab[0]++;
    pthread_mutex_unlock(&ar->mut[0]);

    int current_position = 0;
    int follow = 1;

    while(1){
        int old_position = current_position;
        int secs = rand_r(&ar->seed) %  1320 + 200;          
        usleep(secs * 1000);

        int reand = rand_r(&ar->seed) % 5 + 1;

        int next_position  = current_position + follow*reand;

        if (next_position >= ar->n) {
            next_position = ar->n - 1;
        }

        if (next_position < 0) {
            next_position = 0;
        }


        if(next_position < ar->n){
            if(next_position > current_position){
                pthread_mutex_lock(&ar->mut[next_position]);
                pthread_mutex_lock(&ar->mut[current_position]);

                if(ar->tab[next_position] > 0){
                    printf("waf waf waf\n");
                }
                else{
                    ar->tab[current_position]--;
                    ar->tab[next_position]++;
                    current_position = next_position;

                    printf("from %d ,to %d \n",current_position,next_position);
                }

                pthread_mutex_unlock(&ar->mut[next_position]);
                pthread_mutex_unlock(&ar->mut[old_position]);               
            }
            else{
                pthread_mutex_lock(&ar->mut[current_position]);
                pthread_mutex_lock(&ar->mut[next_position]);

                if(ar->tab[next_position] > 0){
                    printf("waf waf waf");
                }
                else{
                    ar->tab[current_position]--;
                    ar->tab[next_position]++;
                    current_position = next_position;
                }
                pthread_mutex_unlock(&ar->mut[old_position]);
                pthread_mutex_unlock(&ar->mut[next_position]);
            }

            if (current_position == ar->n - 1) {
                follow = -1;
            }

            if (current_position == 0 && follow == -1) {
                pthread_mutex_lock(&ar->mut[0]);
                ar->tab[0]--;
                pthread_mutex_unlock(&ar->mut[0]);
                break;
            }
        }
        // if(current_position == 0){
        //     break;
        // }
        pthread_mutex_lock(ar->mut_finished);
        int stop = *ar->end;
        pthread_mutex_unlock(ar->mut_finished);


        if (stop == 1) {

                pthread_mutex_lock(&ar->mut[current_position]);
                ar->tab[current_position]--;
                pthread_mutex_unlock(&ar->mut[current_position]);
            return NULL;
        }
    }

    pthread_mutex_lock(ar->mut_finished);

    (*ar->finished)++;
    if(*ar->finished <= 3){
        ar->winners[*ar->finished] = ar->id;
    }
    printf("%d\n", *ar->finished);

    pthread_mutex_unlock(ar->mut_finished);
}



int main(int argc,char** argv){
    if(argc < 3){
        usage();
        return EXIT_FAILURE;
    }

    int n = strtol(argv[1],NULL,10);
    
    int m = strtol(argv[2],NULL,10);
    int end = 0;
    sigset_t mask,oldmask;
    
    sigemptyset(&mask);

    sigaddset(&mask,SIGINT);

    pthread_sigmask(SIG_BLOCK,&mask,&oldmask);


    int finished = 0;
    int tab[MAX] = {0};

    pthread_t a;

    pthread_create(&a,NULL,sig_worker,&end);

    pthread_mutex_t mut[MAX];

    pthread_mutex_t mut_finished;
    pthread_mutex_init(&mut_finished,NULL);


    for(int i = 0 ; i < n ;i++){
        pthread_mutex_init(&mut[i],NULL);
    }

    int winners[4];
    argumets ARGS[MAX];

    for(int i = 0; i < m ;i++){

        ARGS[i].seed = rand();
        ARGS[i].tab = tab;
        ARGS[i].n = n;
        ARGS[i].mut = mut;
        ARGS[i].finished = & finished;
        ARGS[i].id = i+1;
        ARGS[i].winners = winners;
        ARGS[i].mut_finished = &mut_finished;
        ARGS[i].end = &end;
        

        int A = pthread_create(&ARGS[i].td,NULL,worker,&ARGS[i]);
        if(A !=0){
            errno = A;
            ERR(
                "pthread create"
            );
        }
    }
    
    while(1){   
        for(int i = 0 ; i < n ; i++){
            pthread_mutex_lock(&mut[i]);
            printf("%d ", tab[i]);
            pthread_mutex_unlock(&mut[i]);
        }
        printf("\n");
        pthread_mutex_lock(&mut_finished);
        int done = finished;
        pthread_mutex_unlock(&mut_finished);
        if(done == m){
            printf("pierwszy pies id: %d\n", winners[1]);
            
            printf("drugi pies id: %d\n", winners[2]);
            
            printf("trzeci pies id: %d\n", winners[3]);

            break;
        }
        if(end == 1){
            break;
        }
        sleep(1);
    }


    for(int i = 0 ; i < m ;i++){
        pthread_join(ARGS[i].td,NULL);
    }
    pthread_join(a, NULL);
    for(int i  = 0 ; i < n;i++){
        pthread_mutex_destroy(&mut[i]);
    }
}