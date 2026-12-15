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

typedef struct argum{
    pthread_t thr;
    unsigned int seed;
    int count;
    float Pi;
} argum;

void* EstimateP(void* args) 
{   
    argum* a =  args;

    float count1 = 0;


    for(int i = 0 ; i < a->count; i++){
        float x = (float) rand_r(&a->seed) / RAND_MAX;
        float y = (float) rand_r(&a->seed) / RAND_MAX;

        if(x * x + y * y <= 1){
            count1++;
        }
    }

    a->Pi =  4 * (float) count1 / a->count;
    return NULL; 

}
int main(int argc,char** args){
    if(argc < 3){
        usage();
        ERR("usage");
    }

    int k = strtol(args[1],NULL,10);
    int n = strtol(args[2],NULL,10);

    if (k <= 0 || k > MAX || n <= 0) usage();

    argum a[MAX];

    for(int i = 0; i < k; i++){
        a[i].count = n;
        a[i].seed = rand();
        int A = pthread_create( &a[i].thr, NULL, EstimateP, &a[i]);

        if(A != 0){
            errno = A;
            ERR("pthread create");
        }
    }


    float sum = 0;
    for(int i = 0; i < k; i++){
        int A = pthread_join(a[i].thr, NULL);

        if (A != 0) {
            errno = A;
            ERR("pthread_join");
        }

        sum += a[i].Pi;
    }

    printf("%f\n",sum / k);
}