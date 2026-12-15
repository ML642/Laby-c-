#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

void usage(char* name){
    fprintf(stderr, "Usage: %s [-n] [-v] -f file [-f file...]\n", name);
    fprintf(stderr, "  -n  number lines\n");
    fprintf(stderr, "  -v  print file names\n");
    fprintf(stderr, "  -f  file to read\n");
}

int main(int argc, char** argv){
    int number_lines = 0;
    int verbose = 0;
    int option;
    char* files[argc];
    int count = 0;

    while((option = getopt(argc, argv, "nvf:")) != -1){
        if(option == 'n'){
            number_lines = 1;
        }
        else if(option == 'v'){
            verbose = 1;
        }
        else if(option == 'f'){
            files[count] = optarg;
            count++;
        }
        else{
            usage(argv[0]);
            return EXIT_FAILURE;
        }
    }

    if(count == 0 || optind != argc){
        usage(argv[0]);
        return EXIT_FAILURE;
    }

    int result = EXIT_SUCCESS;
    for(int i = 0; i < count; i++){
        FILE* file = fopen(files[i], "r");
        if(file == NULL){
            perror(files[i]);
            result = EXIT_FAILURE;
            continue;
        }

        if(verbose)
            printf("==> %s <==\n", files[i]);

        int c;
        int line = 1;
        int start = 1;
        while((c = fgetc(file)) != EOF){
            if(number_lines && start)
                printf("%4d  ", line++);
            putchar(c);
            start = (c == '\n');
        }

        if(ferror(file)){
            perror(files[i]);
            result = EXIT_FAILURE;
        }
        if(fclose(file) == EOF){
            perror(files[i]);
            result = EXIT_FAILURE;
        }
    }

    return result;
}
