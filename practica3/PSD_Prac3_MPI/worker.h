#include "mpi.h"
#include "world.h"

// Enables/Disables the log messages from worker processes
#define DEBUG_WORKER 1

void worker(int worldWidth);

void updateCell(int worldWidth, tCoordinate *c, unsigned short * buffin, unsigned short * buffout);

