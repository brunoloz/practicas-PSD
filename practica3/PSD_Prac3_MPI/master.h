#include "graph.h"
#include "mpi.h"
#include <sys/time.h>

// Enables/Disables the log messages from the master process
#define DEBUG_MASTER 1

// Probability that a cataclysm may occur [0-100] :(
#define PROB_CATACLYSM 100

// Number of iterations between two possible cataclysms
#define ITER_CATACLYSM 5

typedef struct{
    int init_row;
    int num_rows;
}tWorker;

void master(int worldWidth, int worldHeight, int totalIterations, int autoMode, int distModeStatic, int grainSize, 
                SDL_Window* window, SDL_Renderer* renderer, char* outputFile);

void masterSend(int worldWidth, int worldHeight, int* initRow, int* numRowsArea, int dest, unsigned short * currentWorld);

int masterRecv(int worldWidth, int worldHeight, int* initRow, int* numRowsArea, unsigned short* newWorld);

void cataclysm(int worldWidth, int worldHeight, unsigned short* currentWorld, unsigned short* newWorld);


