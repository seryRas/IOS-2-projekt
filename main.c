#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <semaphore.h>
#include <fcntl.h>
#include <time.h>
#include <string.h>
#include <errno.h>
#include <sys/mman.h>


#define MAXN 9999
#define MAXO 9999
#define MINN 0
#define MINO 0
#define KAPPRIVMAX 100
#define KAPPRIVMIN 3
#define MAXDOBAAUTA 10000
#define MINDOBAAUTA 0
#define MAXDOBAPRIV 10000
#define MINDOBAPRIV 0

typedef struct {
    int actionCounter;
    int oAutoToMove;
    int nAutoToMove;
    int moveFree;
    int oAutoMoved;
    int nAutoMoved;
    int totalOAuto;
    int totalNAuto;
} SharedMemory;


SharedMemory *shmem = NULL;
FILE *out = NULL;
sem_t *semaphore = NULL;


void carProcess(int type, int id, long maxDoba){
    fprintf(out, "%d: O %d: started\n", ++shmem->actionCounter, id);
    usleep(rand() % maxDoba);


}

void numberCheck(char *lastChar, long number, long max, long min){
    if(lastChar != "\0"){
        fprintf(stderr, "Wrong argument.\n");
        exit(1);
    }
    if(number > max){
        fprintf(stderr, "%ld is too big.\n", number);
        exit(1);
    }
    if(number < min){
        fprintf(stderr, "%ld is too small\n", number);
        exit(1);
    }
    return;
}


int main(int argc, char *argv[]){
    
    srand(time(NULL));

    if(argc != 6){
        fprintf(stderr, "Wrong amount of arguments\n");
        return 1;
    }
    char *lastChar;
    

    long nAuta = strtol(argv[1], &lastChar, 10);
    numberCheck(lastChar, nAuta, MAXN, MINN);
    long oAuta = strtol(argv[2], &lastChar, 10);
    numberCheck(lastChar, oAuta, MAXO, MINO);
    long kapPrivoz = strtol(argv[3], &lastChar, 10);
    numberCheck(lastChar, kapPrivoz, KAPPRIVMAX, KAPPRIVMIN);
    long maxDobaAuta = strtol(argv[4], &lastChar, 10);
    numberCheck(lastChar, maxDobaAuta, MAXDOBAAUTA, MINDOBAAUTA);
    long maxDobaPrivoz = strtol(argv[5], &lastChar, 10);
    numberCheck(lastChar, maxDobaPrivoz, MAXDOBAPRIV, MINDOBAPRIV);

    out = fopen("proj2.out", "w");
    if(out == NULL){
        fprintf(stderr, "Failed to open file");
        return 1;
    }
    setbuf(out, NULL);


    shmem = mmap(NULL, sizeof(SharedMemory), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if(shmem == MAP_FAILED){
        fprintf(stderr, "Shared memory allocation failied");
        return 1;
    }

    memset(shmem, 0, sizeof(SharedMemory));

    shmem->totalNAuto = nAuta;
    shmem->totalOAuto = oAuta;
    shmem->nAutoToMove = nAuta;
    shmem->oAutoToMove = oAuta;



    semaphore = sem_open("/semaphore", O_CREAT | O_EXCL, 0666, 1);

    pid_t privozFork = fork();
    if(privozFork == 0){
        fprintf(out, "%d: P: started", ++shmem->actionCounter);

    }





    







    return 0;
}


