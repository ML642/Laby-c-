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

#define ERR(source) (perror(source), fprintf(stderr, "%s:%d\n", __FILE__, __LINE__), exit(EXIT_FAILURE))

void usage(){
    printf("./program recipe granny1 granny2");
    exit(EXIT_FAILURE);
}

typedef struct{
    long n;
    unsigned int seed;
    double result;
    pthread_t tid;
} ThreadArgs;

void* MonteCarlo(void *arg){
    ThreadArgs* ab = (ThreadArgs *)arg;
    
    long n = ab->n;
    long count = 0;

    for(int i = 0 ; i < n ;i++){
        double  a = (double)rand_r(&ab->seed)/RAND_MAX;
        double  b = (double)rand_r(&ab->seed)/RAND_MAX;

        if(a*a + b*b <= 1) {
            count++;
        }
    }
    ab->result = 4.0 * count/n;
    
    return NULL;
}

int main(int argc,char** argv){
    if(argc < 2){
        usage();
    }
    long long n = strtol(argv[2], NULL, 10);
    long long k = strtol(argv[1], NULL, 10);

    double sum = 0.0;
    pthread_t tablica[500];
    int count_thread = 0;


    ThreadArgs ab[1000];
    int count2 = 0;

    for(int i = 0 ; i < n ; i++){
        void* result;

        ab[i].n = n;
        ab[i].result = 0;
        ab[i].seed = rand();

        int ret = pthread_create(&ab[i].tid, NULL, MonteCarlo, &ab[i]);

        if (ret != 0)
        {
            errno = ret;
            ERR("pthread_create");
        }
    }
   
   
    for(int i = 0 ; i < n; i++){
        int ret = pthread_join(ab[i].tid,NULL);
        if(ret != 0){
            errno = ret;
            ERR("pthread");
        }
        sum +=  ab[i].result;
    }
            
    printf("%f pi \n" ,sum/n );
    return 0;
}