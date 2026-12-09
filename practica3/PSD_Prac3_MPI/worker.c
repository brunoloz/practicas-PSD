#include "worker.h"

void worker(int worldWidth){

    unsigned short * currentWorld;     
    unsigned short * newWorld;

    unsigned short* top;
    unsigned short* area;
    unsigned short* bottom;

    int rank;
    MPI_Comm_rank( MPI_COMM_WORLD, &rank);

    while(1){

        int numRowsArea;
        MPI_Recv(&numRowsArea, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        if(numRowsArea == END_PROCESSING) break; 

        currentWorld = (unsigned short *) malloc((numRowsArea + 2)* worldWidth * sizeof(unsigned short)); 
        newWorld = (unsigned short *) malloc(numRowsArea * worldWidth * sizeof(unsigned short));        

        int initRow;
        MPI_Recv(&initRow, 1, MPI_INT, 0, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);  

        top = currentWorld;
        area = currentWorld + worldWidth;
        bottom = currentWorld + (numRowsArea + 1) * worldWidth;


        MPI_Recv(top, worldWidth, MPI_UNSIGNED_SHORT, 0, 2, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        MPI_Recv(area, worldWidth * numRowsArea, MPI_UNSIGNED_SHORT, 0, 3, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        MPI_Recv(bottom, worldWidth, MPI_UNSIGNED_SHORT, 0, 4, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        if(DEBUG_WORKER)
            printf("Worker %d: Mi area de trabajo en el tablero es [row (%d-%d)]\n", rank, initRow, initRow + numRowsArea -1);

        for(int i = 1; i <= numRowsArea; i++){
            for(int j = 0; j < worldWidth; j++){

                tCoordinate c;
                c.col = j;
                c.row = i;

                updateCell(worldWidth, &c, currentWorld, newWorld); 
            }

        }

        //envío
        MPI_Send(&numRowsArea, 1, MPI_INT, 0, 0, MPI_COMM_WORLD);
        MPI_Send(&initRow, 1, MPI_INT, 0, 1, MPI_COMM_WORLD);
        MPI_Send(newWorld, worldWidth * numRowsArea, MPI_UNSIGNED_SHORT, 0, 2, MPI_COMM_WORLD);

        if(DEBUG_WORKER)
            printf("Worker %d: Actualizacion del tablero enviada\n", rank);

        free(currentWorld);
        free(newWorld);

    }

}

void updateCell(int worldWidth, tCoordinate *c, unsigned short * currentWorld, unsigned short * newWorld){

    int cell = getCellAtWorld(c, currentWorld, worldWidth);

    //Comprobar vecinos
    tCoordinate destCell;
    int nb_alive = 0;
    int state;

    getCellUp(c, &destCell);
    state = getCellAtWorld(&destCell, currentWorld, worldWidth);
    if(state == CELL_LIVE) nb_alive++;

    getCellDown(c, &destCell);
    state = getCellAtWorld(&destCell, currentWorld, worldWidth);
    if(state == CELL_LIVE) nb_alive++;

    getCellLeft(c, worldWidth, &destCell);
    state = getCellAtWorld(&destCell, currentWorld, worldWidth);
    if(state == CELL_LIVE) nb_alive++;

    getCellRight(c, worldWidth, &destCell);
    state = getCellAtWorld(&destCell, currentWorld, worldWidth);
    if(state == CELL_LIVE) nb_alive++;

    tCoordinate aux;

    getCellLeft(c, worldWidth, &aux); //para calcular diagonales del lado izquierdo
    getCellUp(&aux, &destCell);
    state = getCellAtWorld(&destCell, currentWorld, worldWidth);
    if(state == CELL_LIVE) nb_alive++;
    getCellDown(&aux, &destCell);
    state = getCellAtWorld(&destCell, currentWorld, worldWidth);
    if(state == CELL_LIVE) nb_alive++;

    getCellRight(c, worldWidth, &aux); //para calcular diagonales del lado derecho
    getCellUp(&aux, &destCell);
    state = getCellAtWorld(&destCell, currentWorld, worldWidth);
    if(state == CELL_LIVE) nb_alive++;
    getCellDown(&aux, &destCell);
    state = getCellAtWorld(&destCell, currentWorld, worldWidth);
    if(state == CELL_LIVE) nb_alive++;   


    if(cell == CELL_EMPTY){

        if(nb_alive == 3)
            newWorld[((c->row - 1)*worldWidth)+c->col] = CELL_LIVE;
        else if (nb_alive == 0){

            newWorld[((c->row - 1)*worldWidth)+c->col] = CELL_EMPTY;
            calculateLonelyCell();

        }
        else{
            newWorld[((c->row - 1)*worldWidth)+c->col] = CELL_EMPTY;
        }

    }
    else if(cell == CELL_LIVE){


        if (nb_alive == 0){

            newWorld[((c->row - 1)*worldWidth)+c->col] = CELL_EMPTY;
            calculateLonelyCell();

        }
        else if(nb_alive != 2 && nb_alive != 3)
            newWorld[((c->row - 1)*worldWidth)+c->col] = CELL_EMPTY;
        else
            newWorld[((c->row - 1)*worldWidth)+c->col] = CELL_LIVE;
        
    }


}