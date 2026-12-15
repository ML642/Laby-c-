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
    int *finished;
    long* tab;
    unsigned int sid;
    pthread_mutex_t  *mut;
    pthread_t tid;
} ThreadArgs;
long finished;
long count = 0;

void* increment(void* argss){
    ThreadArgs* a = (ThreadArgs*) argss;
    
    for (long i = 0; i < a->n; i++) {
        int position = 0;
        for (int j = 0; j < 10; j++) {
            position += rand_r(&a->sid) % 2;
        }

        pthread_mutex_lock(a->mut);

        a->tab[position]++;

        pthread_mutex_unlock(a->mut);
    }
    pthread_mutex_lock(a->mut);
    (*a->finished)++;
    pthread_mutex_unlock(a->mut);  

    return NULL;
}



int main(int argc,char** argv){
    if(argc < 2){
        usage();
    }
    long long n = strtol(argv[2], NULL, 10);
    long long k = strtol(argv[1], NULL, 10);
    int finished = 0;

    ThreadArgs a[100];
    pthread_mutex_t mut;
    pthread_mutex_init(&mut,NULL);
    long tab[100] = {0};

    for(int i = 0; i < k; i++){
        a[i].mut = &mut;
        a[i].finished = &finished;
        a[i].tab = tab;
        a[i].sid = rand();
       
        a[i].n = n / k;

        if (i < n % k)
            a[i].n++;

        pthread_create(&a[i].tid,NULL,increment,&a[i]);
        pthread_detach(a[i].tid);   
    }

    while(1){
        pthread_mutex_lock(&mut);
        int done = finished;
        pthread_mutex_unlock(&mut);
        if(done == k){
            break;
        }
        sleep(1);
    }
    pthread_mutex_destroy(&mut);

    long total = 0;
    double sum = 0;

    for (int i = 0; i < 11; i++) {
        printf("Pojemnik %d: %ld\n", i, tab[i]);

        total += tab[i];
        sum += (double)i * tab[i];
    }

    printf("Liczba kulek: %ld\n", total);
    printf("Wartosc oczekiwana: %f\n", sum / total);

}