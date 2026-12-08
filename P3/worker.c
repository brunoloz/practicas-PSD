#include "worker.h"

#define TAG_ROWS   1
#define TAG_TOP    2
#define TAG_AREA   3
#define TAG_BOTTOM 4
#define TAG_RESULT 5


static int countLiveNeighbors(unsigned short* localCurrent, int row, int col, int worldWidth) {
    tCoordinate c = { row, col };
    tCoordinate up, down, left, right;
    tCoordinate upLeft, upRight, downLeft, downRight;

    // Obtener coordenadas de los 8 vecinos
    getCellUp(&c, &up);
    getCellDown(&c, &down);
    getCellLeft(&c, worldWidth, &left);
    getCellRight(&c, worldWidth, &right);

    getCellLeft(&up, worldWidth, &upLeft);
    getCellRight(&up, worldWidth, &upRight);
    getCellLeft(&down, worldWidth, &downLeft);
    getCellRight(&down, worldWidth, &downRight);

    int liveCount = 0;
    if (getCellAtWorld(&upLeft, localCurrent, worldWidth) == CELL_LIVE)    liveCount++;
    if (getCellAtWorld(&up, localCurrent, worldWidth) == CELL_LIVE)        liveCount++;
    if (getCellAtWorld(&upRight, localCurrent, worldWidth) == CELL_LIVE)   liveCount++;
    if (getCellAtWorld(&left, localCurrent, worldWidth) == CELL_LIVE)      liveCount++;
    if (getCellAtWorld(&right, localCurrent, worldWidth) == CELL_LIVE)     liveCount++;
    if (getCellAtWorld(&downLeft, localCurrent, worldWidth) == CELL_LIVE)  liveCount++;
    if (getCellAtWorld(&down, localCurrent, worldWidth) == CELL_LIVE)      liveCount++;
    if (getCellAtWorld(&downRight, localCurrent, worldWidth) == CELL_LIVE) liveCount++;

    return liveCount;
}

void runWorker(int worldWidth, int rank) {
    int numRows = 0;
    int allocatedRows = 0;

    unsigned short* localCurrent = NULL;
    unsigned short* localNew = NULL;

    while (1) {
        
        MPI_Recv(&numRows, 1, MPI_INT, MASTER, TAG_ROWS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        if (numRows == END_PROCESSING) {
            if (DEBUG_WORKER) {
                printf("[WORKER %d] Recibida señal de fin. Terminando...\n", rank);
            }
            break;
        }

        if (numRows > allocatedRows) {
            free(localCurrent);
            free(localNew);

            localCurrent = (unsigned short*) malloc((numRows + 2) * worldWidth * sizeof(unsigned short));
            localNew = (unsigned short*) malloc(numRows * worldWidth * sizeof(unsigned short));

            if (!localCurrent || !localNew) {
                printf("ERROR: No se pudo reservar memoria en el worker %d.\n", rank);
                MPI_Abort(MPI_COMM_WORLD, -1);
            }
            allocatedRows = numRows;
        }

        MPI_Recv(localCurrent, worldWidth, MPI_UNSIGNED_SHORT,
                 MASTER, TAG_TOP, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        MPI_Recv(localCurrent + worldWidth, numRows * worldWidth, MPI_UNSIGNED_SHORT,
                 MASTER, TAG_AREA, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        MPI_Recv(localCurrent + ((numRows + 1) * worldWidth), worldWidth, MPI_UNSIGNED_SHORT,
                 MASTER, TAG_BOTTOM, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        if (DEBUG_WORKER) {
            printf("[WORKER %d] Procesando %d filas...\n", rank, numRows);
        }


        for (int row = 1; row <= numRows; row++) {
            for (int col = 0; col < worldWidth; col++) {
                tCoordinate currentCoord = { row, col };
                tCoordinate destCoord = { row - 1, col };

                unsigned short currentState = getCellAtWorld(&currentCoord, localCurrent, worldWidth);
                int liveNeighbors = countLiveNeighbors(localCurrent, row, col, worldWidth);

                if (liveNeighbors == 0) {
                    calculateLonelyCell();
                }

                unsigned short nextState = CELL_EMPTY;
                if (currentState == CELL_LIVE) {
                    if (liveNeighbors == 2 || liveNeighbors == 3)
                        nextState = CELL_LIVE;
                    else
                        nextState = CELL_EMPTY;
                } else {
                    if (liveNeighbors == 3)
                        nextState = CELL_LIVE;
                    else
                        nextState = CELL_EMPTY;
                }

                setCellAt(&destCoord, localNew, worldWidth, nextState);
            }
        }

        MPI_Send(localNew, numRows * worldWidth, MPI_UNSIGNED_SHORT,
                 MASTER, TAG_RESULT, MPI_COMM_WORLD);
    }

    free(localCurrent);
    free(localNew);
}