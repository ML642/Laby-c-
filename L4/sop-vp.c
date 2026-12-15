#include "video-player.h"
#include <pthread.h>
#include <stdatomic.h>

typedef struct circular_buffer{
    video_frame* frames[BUFFER_SIZE];
    int head;
    int tail;
    int count;
    pthread_mutex_t mut;
} circular_buffer;

typedef struct{
    circular_buffer* first;
    circular_buffer* second;
    atomic_int* finished;
} arguments;

void check_thread(int err, char* source){
    if(err != 0){
        errno = err;
        perror(source);
        exit(EXIT_FAILURE);
    }
}

void wait_5ms(){
    struct timespec delay = {0, 5000000L};
    while(nanosleep(&delay, &delay) == -1 && errno == EINTR){}
}

void circular_buffer_init(circular_buffer* buffer){
    buffer->head = 0;
    buffer->tail = 0;
    buffer->count = 0;
    check_thread(pthread_mutex_init(&buffer->mut, NULL), "pthread_mutex_init");
}

int circular_buffer_push(circular_buffer* buffer, video_frame* frame, atomic_int* finished){
    while(!atomic_load(finished)){
        pthread_mutex_lock(&buffer->mut);
        if(buffer->count < BUFFER_SIZE){
            buffer->frames[buffer->head] = frame;
            buffer->head = (buffer->head + 1) % BUFFER_SIZE;
            buffer->count++;
            pthread_mutex_unlock(&buffer->mut);
            return 1;
        }
        pthread_mutex_unlock(&buffer->mut);
        wait_5ms();
    }
    return 0;
}

video_frame* circular_buffer_pop(circular_buffer* buffer, atomic_int* finished){
    while(!atomic_load(finished)){
        pthread_mutex_lock(&buffer->mut);
        if(buffer->count > 0){
            video_frame* frame = buffer->frames[buffer->tail];
            buffer->tail = (buffer->tail + 1) % BUFFER_SIZE;
            buffer->count--;
            pthread_mutex_unlock(&buffer->mut);
            return frame;
        }
        pthread_mutex_unlock(&buffer->mut);
        wait_5ms();
    }
    return NULL;
}

void circular_buffer_destroy(circular_buffer* buffer){
    while(buffer->count > 0){
        free(buffer->frames[buffer->tail]);
        buffer->tail = (buffer->tail + 1) % BUFFER_SIZE;
        buffer->count--;
    }
    pthread_mutex_destroy(&buffer->mut);
}

void* decoder(void* arg){
    arguments* ar = arg;
    while(!atomic_load(ar->finished)){
        video_frame* frame = decode_frame();
        if(!circular_buffer_push(ar->first, frame, ar->finished)){
            free(frame);
            break;
        }
    }
    return NULL;
}

void* transformer(void* arg){
    arguments* ar = arg;
    while(!atomic_load(ar->finished)){
        video_frame* frame = circular_buffer_pop(ar->first, ar->finished);
        if(frame == NULL)
            break;
        transform_frame(frame);
        if(!circular_buffer_push(ar->second, frame, ar->finished)){
            free(frame);
            break;
        }
    }
    return NULL;
}

void* displayer(void* arg){
    arguments* ar = arg;
    struct timespec last;
    int first = 1;
    while(!atomic_load(ar->finished)){
        video_frame* frame = circular_buffer_pop(ar->second, ar->finished);
        if(frame == NULL)
            break;

        if(!first){
            struct timespec next = last;
            next.tv_nsec += 33333334L;
            if(next.tv_nsec >= 1000000000L){
                next.tv_sec++;
                next.tv_nsec -= 1000000000L;
            }
            int err;
            do{
                err = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
            }while(err == EINTR);
            check_thread(err, "clock_nanosleep");
        }
        if(atomic_load(ar->finished)){
            free(frame);
            break;
        }
        if(clock_gettime(CLOCK_MONOTONIC, &last) == -1){
            perror("clock_gettime");
            free(frame);
            exit(EXIT_FAILURE);
        }
        first = 0;
        display_frame(frame);
    }
    return NULL;
}

int main(int argc, char* argv[]){
    UNUSED(argc);
    UNUSED(argv);

    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGINT);
    check_thread(pthread_sigmask(SIG_BLOCK, &mask, NULL), "pthread_sigmask");

    circular_buffer first, second;
    circular_buffer_init(&first);
    circular_buffer_init(&second);
    atomic_int finished = 0;
    arguments args = {&first, &second, &finished};
    pthread_t decode_thread, transform_thread, display_thread;

    check_thread(pthread_create(&decode_thread, NULL, decoder, &args), "pthread_create");
    check_thread(pthread_create(&transform_thread, NULL, transformer, &args), "pthread_create");
    check_thread(pthread_create(&display_thread, NULL, displayer, &args), "pthread_create");

    int signo;
    check_thread(sigwait(&mask, &signo), "sigwait");
    atomic_store(&finished, 1);

    check_thread(pthread_join(decode_thread, NULL), "pthread_join");
    check_thread(pthread_join(transform_thread, NULL), "pthread_join");
    check_thread(pthread_join(display_thread, NULL), "pthread_join");
    circular_buffer_destroy(&first);
    circular_buffer_destroy(&second);
    return EXIT_SUCCESS;
}
