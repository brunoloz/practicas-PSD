#include "master.h"

#define TAG_ROWS   1
#define TAG_TOP    2
#define TAG_AREA   3
#define TAG_BOTTOM 4
#define TAG_RESULT 5



static void sendBlockToWorker(unsigned short* currentWorld, int worldWidth, int worldHeight,
                              int startRow, int rowsToSend, int workerRank) {
    unsigned short* top;
    unsigned short* area;
    unsigned short* bottom;

    if (startRow == 0)
        top = currentWorld + ((worldHeight - 1) * worldWidth);
    else
        top = currentWorld + ((startRow - 1) * worldWidth);

  
    area = currentWorld + (startRow * worldWidth);

    
    if (startRow + rowsToSend == worldHeight)
        bottom = currentWorld;
    else
        bottom = currentWorld + ((startRow + rowsToSend) * worldWidth);

    if (DEBUG_MASTER) {
        printf("[MASTER] Enviando a worker %d -> startRow: %d, numRows: %d\n",
               workerRank, startRow, rowsToSend);
    }

    MPI_Send(&rowsToSend, 1, MPI_INT, workerRank, TAG_ROWS, MPI_COMM_WORLD);
    MPI_Send(top, worldWidth, MPI_UNSIGNED_SHORT, workerRank, TAG_TOP, MPI_COMM_WORLD);
    MPI_Send(area, rowsToSend * worldWidth, MPI_UNSIGNED_SHORT, workerRank, TAG_AREA, MPI_COMM_WORLD);
    MPI_Send(bottom, worldWidth, MPI_UNSIGNED_SHORT, workerRank, TAG_BOTTOM, MPI_COMM_WORLD);
}


static void applyCataclysm(unsigned short* currentWorld, unsigned short* newWorld,
                           int worldWidth, int worldHeight) {
    int midRow = worldHeight / 2;
    int midCol = worldWidth / 2;

    
    for (int col = 0; col < worldWidth; col++) {
        newWorld[midRow * worldWidth + col] = CELL_EMPTY;
        currentWorld[midRow * worldWidth + col] = CELL_CATACLYSM;
    }

    
    for (int row = 0; row < worldHeight; row++) {
        newWorld[row * worldWidth + midCol] = CELL_EMPTY;
        currentWorld[row * worldWidth + midCol] = CELL_CATACLYSM;
    }

    if (DEBUG_MASTER) {
        printf("[MASTER] ¡Cataclismo aplicado en fila %d y columna %d!\n", midRow, midCol);
    }
}

void runMaster(int worldWidth, int worldHeight, int totalIterations,
               int autoMode, char* outputFile, int distModeStatic,
               int grainSize, int numProcesses,
               SDL_Window* window, SDL_Renderer* renderer) {

    int numWorkers = numProcesses - 1;

    unsigned short* currentWorld = (unsigned short*) malloc(worldWidth * worldHeight * sizeof(unsigned short));
    unsigned short* newWorld = (unsigned short*) malloc(worldWidth * worldHeight * sizeof(unsigned short));

    int* workerStartRow = (int*) malloc(numProcesses * sizeof(int));
    int* workerNumRows = (int*) malloc(numProcesses * sizeof(int));

    if (!currentWorld || !newWorld || !workerStartRow || !workerNumRows) {
        printf("ERROR: No se pudo reservar memoria en el proceso master.\n");
        MPI_Abort(MPI_COMM_WORLD, -1);
    }

    // Init de tableros
    clearWorld(currentWorld, worldWidth, worldHeight);
    clearWorld(newWorld, worldWidth, worldHeight);
    initRandomWorld(currentWorld, worldWidth, worldHeight);

    // Bucle principal de iteraciones
    for (int iter = 1; iter <= totalIterations; iter++) {
        int activeWorkers = 0;

        if (distModeStatic) {
            
            int baseRows = worldHeight / numWorkers;
            int remRows = worldHeight % numWorkers;
            int currentRow = 0;

            
            for (int w = 1; w <= numWorkers; w++) {
                int rowsToSend = baseRows + (w > (numWorkers - remRows) ? 1 : 0);

                if (rowsToSend > 0) {
                    workerStartRow[w] = currentRow;
                    workerNumRows[w] = rowsToSend;
                    sendBlockToWorker(currentWorld, worldWidth, worldHeight,
                                      currentRow, rowsToSend, w);
                    currentRow += rowsToSend;
                    activeWorkers++;
                }
            }

            while (activeWorkers > 0) {
                MPI_Status status;
                MPI_Probe(MPI_ANY_SOURCE, TAG_RESULT, MPI_COMM_WORLD, &status);
                int src = status.MPI_SOURCE;

                MPI_Recv(newWorld + (workerStartRow[src] * worldWidth),
                         workerNumRows[src] * worldWidth,
                         MPI_UNSIGNED_SHORT, src, TAG_RESULT,
                         MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                activeWorkers--;
            }

        } else {
            
            int nextRow = 0;

            for (int w = 1; w <= numWorkers && nextRow < worldHeight; w++) {
                int rowsToSend = (nextRow + grainSize <= worldHeight) ? grainSize : (worldHeight - nextRow);

                workerStartRow[w] = nextRow;
                workerNumRows[w] = rowsToSend;
                sendBlockToWorker(currentWorld, worldWidth, worldHeight,
                                  nextRow, rowsToSend, w);
                nextRow += rowsToSend;
                activeWorkers++;
            }

            while (activeWorkers > 0) {
                MPI_Status status;
                MPI_Probe(MPI_ANY_SOURCE, TAG_RESULT, MPI_COMM_WORLD, &status);
                int src = status.MPI_SOURCE;

                MPI_Recv(newWorld + (workerStartRow[src] * worldWidth),
                         workerNumRows[src] * worldWidth,
                         MPI_UNSIGNED_SHORT, src, TAG_RESULT,
                         MPI_COMM_WORLD, MPI_STATUS_IGNORE);

                if (nextRow < worldHeight) {
                    int rowsToSend = (nextRow + grainSize <= worldHeight) ? grainSize : (worldHeight - nextRow);
                    workerStartRow[src] = nextRow;
                    workerNumRows[src] = rowsToSend;
                    sendBlockToWorker(currentWorld, worldWidth, worldHeight,
                                      nextRow, rowsToSend, src);
                    nextRow += rowsToSend;
                } else {
                    activeWorkers--;
                }
            }
        }

        
        if ((iter % ITER_CATACLYSM == 0) && ((rand() % 100) < PROB_CATACLYSM)) {
            applyCataclysm(currentWorld, newWorld, worldWidth, worldHeight);
        }

        SDL_Event event;
        while (SDL_PollEvent(&event)) {}

        SDL_SetRenderDrawColor(renderer, 0x00, 0x00, 0x00, 0x00);
        SDL_RenderClear(renderer);
        drawWorld(currentWorld, newWorld, renderer, 0, worldHeight - 1, worldWidth, worldHeight);
        SDL_RenderPresent(renderer);
        SDL_UpdateWindowSurface(window);

        if (!autoMode) {
            printf("Iteración %d/%d completada. Pulsa Enter para continuar...\n", iter, totalIterations);
            getchar();
        }


        unsigned short* aux = currentWorld;
        currentWorld = newWorld;
        newWorld = aux;
    }

    saveImage(renderer, outputFile, worldWidth * CELL_SIZE, worldHeight * CELL_SIZE);

    // Avisar a todos los workers de que ha terminado el procesamiento
    int endSignal = END_PROCESSING;
    for (int w = 1; w <= numWorkers; w++) {
        MPI_Send(&endSignal, 1, MPI_INT, w, TAG_ROWS, MPI_COMM_WORLD);
    }

    free(currentWorld);
    free(newWorld);
    free(workerStartRow);
    free(workerNumRows);
}