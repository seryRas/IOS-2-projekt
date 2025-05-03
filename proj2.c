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
    int loadedN;
    int loadedO;
    int nAutoAtPort[2];
    int oAutoAtPort[2];
} SharedMemory;

typedef struct {
    sem_t *mutex;
    sem_t *loadingO[2];
    sem_t *loadingN[2];
    sem_t *unloading;
    sem_t *loaded;
    sem_t *unloaded;

} Semaphores;

SharedMemory *shmem = NULL;
FILE *out = NULL;

Semaphores semList;


void cleanup(){
    if(semList.loadingO[0] != NULL){
        sem_close(semList.loadingO[0]);
        sem_unlink("/loadingO0");
    }    
    if(semList.loadingO[1] != NULL){
        sem_close(semList.loadingO[1]);
        sem_unlink("/loadingO1");
    }    

    if(semList.loadingN[0] != NULL){
        sem_close(semList.loadingN[0]);
        sem_unlink("/loadingN0");
    }
    if(semList.loadingN[1] != NULL){
        sem_close(semList.loadingN[1]);
        sem_unlink("/loadingN1");
    }

    if(semList.loaded != NULL){
        sem_close(semList.loaded);
        sem_unlink("/loaded");
    }
    if(semList.unloaded != NULL){
        sem_close(semList.unloaded);
        sem_unlink("/unloaded");
    }

    if(semList.unloading != NULL){
        sem_close(semList.unloading);
        sem_unlink("/unloading");
    }
    if(semList.mutex != NULL){
        sem_close(semList.mutex);
        sem_unlink("/mutex");
    }
    if(shmem != NULL){
        munmap(shmem, sizeof(SharedMemory));
    }
    if(out != NULL){
        fclose(out);
    }
}


void numberCheck(char *lastChar, long number, long max, long min){
    if(*lastChar != '\0'){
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

void oAutoF(int id, int maxDoba, int port){
    usleep(rand() % (maxDoba + 1));

    sem_wait(semList.mutex);
    fprintf(out, "%d: O %d: arrived to %d\n", ++shmem->actionCounter, id, port);
    shmem->oAutoAtPort[port]++;
    sem_post(semList.mutex);

    sem_wait(semList.loadingO[port]);
    sem_wait(semList.mutex);
    fprintf(out, "%d: O %d: boarding\n", ++shmem->actionCounter, id);
    int newPort = (port + 1) % 2;
    sem_post(semList.mutex);
    sem_post(semList.loaded);


    sem_wait(semList.unloading);
    sem_wait(semList.mutex);
    shmem->loadedO--;
    fprintf(out, "%d: O %d: leaving in %d\n", ++shmem->actionCounter, id, newPort);
    shmem->oAutoToMove--;
    sem_post(semList.mutex);
    sem_post(semList.unloaded);

    exit(0);
}

void nAutoF(int id, int maxDoba, int port){
    usleep(rand() % (maxDoba + 1));

    sem_wait(semList.mutex);
    shmem->nAutoAtPort[port]++;
    fprintf(out, "%d: N %d: arrived to %d\n", ++shmem->actionCounter, id, port);
    sem_post(semList.mutex);

    sem_wait(semList.loadingN[port]);
    sem_wait(semList.mutex);
    fprintf(out, "%d: N %d: boarding\n", ++shmem->actionCounter, id);
    int newPort = (port + 1) % 2;
    sem_post(semList.mutex);
    sem_post(semList.loaded);
    
    sem_wait(semList.unloading);
    sem_wait(semList.mutex);
    shmem->loadedN--;
    fprintf(out, "%d: N %d: leaving in %d\n", ++shmem->actionCounter, id, newPort);
    shmem->nAutoToMove--;
    sem_post(semList.mutex);
    sem_post(semList.unloaded);

    exit(0);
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
    long capacity = strtol(argv[3], &lastChar, 10);
    numberCheck(lastChar, capacity, KAPPRIVMAX, KAPPRIVMIN);
    long maxDobaAuta = strtol(argv[4], &lastChar, 10);
    numberCheck(lastChar, maxDobaAuta, MAXDOBAAUTA, MINDOBAAUTA);
    long maxDobaPrivoz = strtol(argv[5], &lastChar, 10);
    numberCheck(lastChar, maxDobaPrivoz, MAXDOBAPRIV, MINDOBAPRIV);


    out = fopen("proj2.out", "w");
    if(out == NULL){
        fprintf(stderr, "Failed to open file\n");
        return 1;
    }
    setbuf(out, NULL);


    shmem = mmap(NULL, sizeof(SharedMemory), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if(shmem == MAP_FAILED){
        fprintf(stderr, "Shared memory allocation failied\n");
        fclose(out);
        return 1;
    }

    memset(shmem, 0, sizeof(SharedMemory));

    shmem->nAutoToMove = nAuta;
    shmem->oAutoToMove = oAuta;


    sem_unlink("/loadingO0");
    semList.loadingO[0] = sem_open("/loadingO0", O_CREAT | O_EXCL, 0666, 0);
    if(semList.loadingO[0] == SEM_FAILED){
        fprintf(stderr, "Failed to open semaphore loadingO\n");
        cleanup();
        return 1;
    }
    sem_unlink("/loadingO1");
    semList.loadingO[1] = sem_open("/loadingO1", O_CREAT | O_EXCL, 0666, 0);
    if(semList.loadingO[1] == SEM_FAILED){
        fprintf(stderr, "Failed to open semaphore loadingO1\n");
        cleanup();
        return 1;
    }

    sem_unlink("/loadingN0");
    semList.loadingN[0] = sem_open("/loadingN0", O_CREAT | O_EXCL, 0666, 0);
    if(semList.loadingN[0] == SEM_FAILED){
        fprintf(stderr, "Failed to open semaphore loadingN0\n");
        cleanup();
        return 1;
    }
    sem_unlink("/loadingN1");
    semList.loadingN[1] = sem_open("/loadingN1", O_CREAT | O_EXCL, 0666, 0);
    if(semList.loadingN[1] == SEM_FAILED){
        fprintf(stderr, "Failed to open semaphore loadingN0\n");
        cleanup();
        return 1;
    }


    sem_unlink("/unloading");
    semList.unloading = sem_open("/unloading", O_CREAT | O_EXCL, 0666, 0);
    if(semList.unloading == SEM_FAILED){
        fprintf(stderr, "Failed to open semaphore unloading\n");
        cleanup();
        return 1;
    }
    sem_unlink("/mutex");
    semList.mutex = sem_open("/mutex", O_CREAT | O_EXCL, 0666, 1);
    if(semList.mutex == SEM_FAILED){
        fprintf(stderr, "Failed to open semaphore mutex\n");
        cleanup();
        return 1;
    }
    sem_unlink("/loaded");
    semList.loaded = sem_open("/loaded", O_CREAT | O_EXCL, 0666, 0);
    if(semList.loaded == SEM_FAILED){
        fprintf(stderr, "Failed to open semaphore loaded\n");
        cleanup();
        return 1;
    }
    sem_unlink("/unloaded");
    semList.unloaded = sem_open("/unloaded", O_CREAT | O_EXCL, 0666, 0);
    if(semList.unloaded == SEM_FAILED){
        fprintf(stderr, "Failed to open semaphore unloaded\n");
        cleanup();
        return 1;
    }


    pid_t privozFork = fork();
    if(privozFork < 0){
        fprintf(stderr, "Failed to fork\n");
        cleanup();
        return 1;
    }
    if(privozFork == 0){
        int loaded = 0;
        sem_wait(semList.mutex);
        fprintf(out, "%d: P: started\n", ++shmem->actionCounter);
        sem_post(semList.mutex);
        usleep(rand() % (maxDobaPrivoz + 1));
        int port = 0;
        while(1){
            sem_wait(semList.mutex);
            fprintf(out, "%d: P: arrived to %d\n", ++shmem->actionCounter, port);
            sem_post(semList.mutex);
            while((shmem->loadedN + shmem->loadedO) > 0){
                sem_post(semList.unloading);
                sem_wait(semList.unloaded);
            }
            loaded = 0;
            
            sem_wait(semList.mutex);
            shmem->loadedN = 0;
            shmem->loadedO = 0; 
            sem_post(semList.mutex);

            while(loaded < capacity){
                if(shmem->nAutoAtPort[port] > 0 && (capacity - loaded) >= 3){
                    sem_post(semList.loadingN[port]);
                    sem_wait(semList.mutex);
                    loaded += 3;
                    shmem->loadedN++;
                    shmem->nAutoAtPort[port]--;
                    sem_post(semList.mutex);
                    sem_wait(semList.loaded);
                }
                if(shmem->oAutoAtPort[port] > 0 && (capacity - loaded) > 0){
                    sem_post(semList.loadingO[port]);
                    sem_wait(semList.mutex);
                    loaded++;
                    shmem->loadedO++;
                    shmem->oAutoAtPort[port]--;
                    sem_post(semList.mutex);
                    sem_wait(semList.loaded);
                }
                if(shmem->oAutoAtPort[port] == 0 && (capacity - loaded) < 3){
                    break;
                }
                if((shmem->nAutoAtPort[port] == 0) && (shmem->oAutoAtPort[port] == 0)){
                    break;
                }
            }
            sem_wait(semList.mutex);
            fprintf(out, "%d: P: leaving %d\n", ++shmem->actionCounter, port);
            sem_post(semList.mutex);
            port = (port + 1) % 2;

            usleep(rand() % (maxDobaPrivoz + 1));

            if((shmem->nAutoToMove <= 0) && (shmem->oAutoToMove <= 0)){
                sem_wait(semList.mutex);
                fprintf(out, "%d: P: finish\n", ++shmem->actionCounter);
                sem_post(semList.mutex);
                cleanup();
                exit(0);
            }

        }
        
    }


    int portN;
    for(int i = 1; i < (nAuta + 1); i++){
        pid_t nAutoFork = fork();
        portN = rand() % 2;
        if(nAutoFork == 0){
            sem_wait(semList.mutex);
            fprintf(out, "%d: N %d: started\n", ++shmem->actionCounter, i);
            sem_post(semList.mutex);
            int portN = rand() % 2;
            nAutoF(i, maxDobaAuta, portN);
        }
        else if(nAutoFork < 0){
            fprintf(stderr, "Failed to fork\n");
            cleanup();
            return 1;
        }
    }


    int portO;
    for(int i = 1; i < (oAuta + 1); i++){
        pid_t oAutoFork = fork();
        portO = rand() % 2;
        if(oAutoFork == 0){
            sem_wait(semList.mutex);
            fprintf(out, "%d: O %d: started\n", ++shmem->actionCounter, i);
            sem_post(semList.mutex);
            oAutoF(i, maxDobaAuta, portO);
        }
        else if(oAutoFork < 0){
            fprintf(stderr, "Failed to fork\n");
            cleanup();
            return 1;
        }        
    }
    for(int i = 0; i < nAuta + oAuta; i++){
        wait(NULL);
    }

    cleanup();
    return 0;
}