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

struct args{
    int pid;
    pthread_t thread;
    pthread_mutex_t *mut;
};

int counter = 0;

void cleanup(void* arg){
    struct args* res = (struct args*)arg;
    pthread_mutex_lock(res->mut);

    counter--;

    pthread_mutex_unlock(res->mut);
}


void* handler(void* arg){
    pthread_cleanup_push(cleanup,arg);
    pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
    struct args* res = (struct args*)arg;


    pthread_setcancelstate(PTHREAD_CANCEL_DISABLE,NULL);
    pthread_mutex_lock(res->mut);

    counter++;

    pthread_mutex_unlock(res->mut);

    
    
    sleep(10);
    pthread_setcancelstate(PTHREAD_CANCEL_ENABLE,NULL);

    pthread_cleanup_pop(1);
    

    return NULL;
}


int main(){
    pthread_mutex_t mut;
    
    pthread_mutex_init(&mut,NULL);

    struct args arg;

    arg.mut = &mut;

    pthread_create(&arg.thread,NULL,handler,&arg);


    pthread_cancel(arg.thread);

    void* res;
    pthread_join(arg.thread,&res);
    if(res == PTHREAD_CANCELED){
        printf("CANCELED");
    }
    pthread_mutex_destroy(&mut);

    return EXIT_SUCCESS;
}