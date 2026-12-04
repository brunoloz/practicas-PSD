#include "worker.h"

void updateCell(int worldWidth, tCoordinate *c, unsigned short * actual, unsigned short * next){

    int cell = getCellAtWorld(c, actual, worldWidth);

    //Comprobar vecinos
    tCoordinate destCell;
    int nb_alive = 0;
    int state;

    getCellUp(c, &destCell);
    state = getCellAtWorld(&destCell, actual, worldWidth);
    if(state == CELL_LIVE) nb_alive++;

    getCellDown(c, &destCell);
    state = getCellAtWorld(&destCell, actual, worldWidth);
    if(state == CELL_LIVE) nb_alive++;

    getCellLeft(c, worldWidth, &destCell);
    state = getCellAtWorld(&destCell, actual, worldWidth);
    if(state == CELL_LIVE) nb_alive++;

    getCellRight(c, worldWidth, &destCell);
    state = getCellAtWorld(&destCell, actual, worldWidth);
    if(state == CELL_LIVE) nb_alive++;

    tCoordinate aux;

    getCellLeft(c, worldWidth, &aux); //para calcular diagonales del lado izquierdo
    getCellUp(&aux, &destCell);
    state = getCellAtWorld(&destCell, actual, worldWidth);
    if(state == CELL_LIVE) nb_alive++;
    getCellDown(&aux, &destCell);
    state = getCellAtWorld(&destCell, actual, worldWidth);
    if(state == CELL_LIVE) nb_alive++;

    getCellRight(c, worldWidth, &aux); //para calcular diagonales del lado derechoS
    getCellUp(&aux, &destCell);
    state = getCellAtWorld(&destCell, actual, worldWidth);
    if(state == CELL_LIVE) nb_alive++;
    getCellDown(&aux, &destCell);
    state = getCellAtWorld(&destCell, actual, worldWidth);
    if(state == CELL_LIVE) nb_alive++;   


    if(cell == CELL_EMPTY){

        if(nb_alive == 3)
            next[((c->row - 1)*worldWidth)+c->col] = CELL_LIVE;
        else if (nb_alive == 0){

            next[((c->row - 1)*worldWidth)+c->col] = CELL_EMPTY;
            calculateLonelyCell();

        }
        else{
            next[((c->row - 1)*worldWidth)+c->col] = CELL_EMPTY;
        }

    }
    else if(cell == CELL_LIVE){

        if(nb_alive != 2 && nb_alive != 3)
            next[((c->row - 1)*worldWidth)+c->col] = CELL_EMPTY;
        else
            next[((c->row - 1)*worldWidth)+c->col] = CELL_LIVE;
        
    }


}