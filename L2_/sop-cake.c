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
#include <sys/uio.h>
// #include <sys/mman.h>

#define ERR(source) (perror(source), fprintf(stderr, "%s:%d\n", __FILE__, __LINE__), exit(EXIT_FAILURE))

void usage(){
    printf("./program recipe granny1 granny2");
    exit(EXIT_FAILURE);
}

int main(int argc,char** argv){
    if(argc < 3){
        usage();
    }
    int ex = 1;
    struct stat st;
    if(lstat(argv[1],&st) == -1){
        if(errno == ENOENT){
            ex = 0;
        }
        else{
            ERR("lstat");
        }
    }
    int fd = open( argv[1], O_RDWR | O_CREAT , 0644 );
    if(fd == -1){
                ERR("open");
            }
    if(ex == 0){
            
            char s[64];
            for(int i = 0 ; i < 63;i++){
                s[i] = ' '; 
            }  
            s[63] = '\n';
            
            for(int i = 0; i < 32 ;i++){
                int writen = write(fd,s,64);
                if(writen == -1 || writen < 64){
                    ERR("write");
                }
            }
    }
    int size = 0;
    if((size=lseek(fd,0,SEEK_END)) == -1){
        ERR("lseek");
    }
    if(size != 2048){
        fprintf(stderr,"Ta ksiega to nie przepis!");
        return EXIT_FAILURE;    
    }

    int fd2 = open(argv[2],O_RDONLY);
    if(fd2 == -1){
        if(errno == ENOENT){
            fprintf(stderr,"Nie ma babci na wieży %s",argv[2]);
        }
        return EXIT_FAILURE;
    }
    struct stat st2;
    if(fstat(fd2,&st2) == -1){
        ERR("fstat");
    }
    if(!S_ISFIFO(st2.st_mode)){
        fprintf(stderr,"Nie ma babci na wieży X");
        return EXIT_FAILURE;
    }
    int rdd = 0;
    while (1) {
        char buff[128];
        ssize_t rd = read(fd2, buff, sizeof(buff));
        if (rd == 0)
            break;
        if (rd == -1)
            ERR("read");
        write(STDOUT_FILENO, buff, rd);
    }
    


    if(close(fd)){
        ERR("close");
    }
    if(close(fd2)){
        ERR("close fd2");
    }

}
