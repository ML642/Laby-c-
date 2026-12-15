#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <ftw.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
//#include <sys/uio.h>
// #include <sys/mman.h>
#include <pthread.h>


#define MAX 500
#define ERR(source) (perror(source), fprintf(stderr, "%s:%d\n", __FILE__, __LINE__), exit(EXIT_FAILURE))

void usage(){
    printf("./program count1 count2");
    exit(EXIT_FAILURE);
}



typedef struct arguments
{
    pthread_t pd;

    pthread_mutex_t* mutex_tab;

    pthread_mutex_t* count_mutex;

    unsigned int seed;

    int* finished;

    int* count_balls;

    int* bins;
} arguments;


void* worker(void* argum){
    arguments* args = argum;


    while(1){
        int position1 = -1;
        int position2 = -1;

        pthread_mutex_lock(args->count_mutex);

        if(*args->count_balls > 0){

            if(*args->count_balls > 1){
                *args->count_balls = *args->count_balls - 2;
                position1 = 0;
                position2 = 0;
            }
            else{
                *args->count_balls = *args->count_balls - 1;
                position1 = 0;
            }
        }
        else{
            pthread_mutex_unlock(args->count_mutex);
            break;
        }
        pthread_mutex_unlock(args->count_mutex);


        for (int i = 0; i < 10; i++) {
            position1 += rand_r(&args->seed) % 2;
            if(position2 != -1){
                position2 += rand_r(&args->seed) % 2;
            }
        }

        if(position2 == -1){
                pthread_mutex_lock(&args->mutex_tab[position1]);

                args->bins[position1]++;

                pthread_mutex_unlock(&args->mutex_tab[position1]);
        }
        else{
            if(position1 > position2){
                int temp = position1;
                position1 = position2;
                position2 = temp;
            }
            
            if(position1 == position2){
                pthread_mutex_lock(&args->mutex_tab[position1]);

                args->bins[position1] += 2;

                pthread_mutex_unlock(&args->mutex_tab[position1]);
            }
            else{
                pthread_mutex_lock(&args->mutex_tab[position1]);
                pthread_mutex_lock(&args->mutex_tab[position2]);

                args->bins[position2] +=1;
                args->bins[position1] +=1;

                pthread_mutex_unlock(&args->mutex_tab[position1]);
                pthread_mutex_unlock(&args->mutex_tab[position2]);
                
            }
        }
    }
    
    pthread_mutex_lock(args->count_mutex);

    (*args->finished)++;

    pthread_mutex_unlock(args->count_mutex);
    
    return NULL;
}


int main(int argc, char** argv){
    if(argc < 3){
        usage();
    }

    int k = strtol(argv[1],NULL,10);
    int n = strtol(argv[2],NULL,10);

    arguments par[500];

    pthread_mutex_t mutexes[11];

    pthread_mutex_t closed_mutex;

    pthread_mutex_init(&closed_mutex,NULL);

    for(int i = 0 ; i < 11;i++){
        pthread_mutex_init(&mutexes[i],NULL);
    }
    int bins[11] = {0};
    int* Count = malloc(sizeof(int));
    int* count_balls = malloc(sizeof(int));
    if(Count == NULL){
        ERR("malloc");
    } 
    *Count = 0;
    *count_balls = n;


    for(int i = 0 ;i < k ;i++){
        par[i].mutex_tab = mutexes;
        par[i].count_mutex = &closed_mutex;
        par[i].seed = rand();
        par[i].finished = Count;
        par[i].count_balls = count_balls;
        par[i].bins = bins;

        int A = pthread_create(&par[i].pd,NULL,worker,&par[i]);

        if(A != 0 ){
            errno = A;
            ERR("pthread_create");
        }

        pthread_detach(par[i].pd);
    }

    while (1) {
        pthread_mutex_lock(&closed_mutex);

        int done = *Count;

        pthread_mutex_unlock(&closed_mutex);

        if (done == k)
            break;

        sleep(1);
    }
    
    int sum = 0;
    double weighted_sum = 0;

    for (int i = 0; i < 11; i++) {
        printf("Bin %d: %d\n", i, bins[i]);

        sum += bins[i];
        weighted_sum += (double)i * bins[i];
    }

    printf("Total: %d\n", sum);
    printf("Expected value: %f\n", weighted_sum / sum);


    //lets destroy all of the mutex

    for(int i = 0 ; i < 11 ;i++){
        pthread_mutex_destroy(&mutexes[i]);
    }
    pthread_mutex_destroy(&closed_mutex);
    free(Count);
    free(count_balls);

}