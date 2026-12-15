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
    double result;
    pthread_mutex_t  *mut;
    pthread_t tid;
} ThreadArgs;
long finished;
long count = 0;

void* increment(void* argss){
    ThreadArgs* a = (ThreadArgs*) argss;
    
    pthread_mutex_lock(a->mut);

    count++;
    finished++;

    pthread_mutex_unlock(a->mut);  

    return NULL;
}


int main(int argc,char** argv){
    if(argc < 2){
        usage();
    }
    long long n = strtol(argv[2], NULL, 10);
    long long k = strtol(argv[1], NULL, 10);

    ThreadArgs a[100];
    pthread_mutex_t mut;
    pthread_mutex_init(&mut,NULL);

    for(int i = 0 ; i < n ; i++){
        
        a[i].mut = &mut;
        a[i].n = i;
        pthread_create(&a[i].tid,NULL,increment,&a[i]);
        pthread_detach(a[i].tid);   

    }
    while (1) {
            pthread_mutex_lock(&mut);

            int done = finished;

            pthread_mutex_unlock(&mut);

            if (done == k)
                break;

            usleep(1000);
    }
    pthread_mutex_destroy(&mut);
    printf("%d",count);
}