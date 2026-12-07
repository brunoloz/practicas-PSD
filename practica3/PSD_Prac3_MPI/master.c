#include "master.h"

void master(int worldWidth, int worldHeight, int totalIterations, int autoMode, int distModeStatic, int grainSize, SDL_Window* window, SDL_Renderer* renderer, char* outputFile){

	// User's input and events
	char ch;
	int isquit = 0;
	SDL_Event event;

    MPI_Status status;

    // Create empty worlds
    unsigned short * currentWorld = (unsigned short*) malloc (worldWidth * worldHeight * sizeof (unsigned short));
	unsigned short * newWorld = (unsigned short*) malloc (worldWidth * worldHeight * sizeof (unsigned short));
	clearWorld (currentWorld, worldWidth, worldHeight);
	clearWorld (newWorld, worldWidth, worldHeight);

    initRandomWorld(currentWorld, worldWidth, worldHeight);
    printf("World initialized\n");

    SDL_SetRenderDrawColor(renderer, 0x00, 0x00, 0x00, 0x00);
    SDL_RenderClear(renderer);
    drawWorld(newWorld, currentWorld, renderer, 0, worldHeight - 1, worldWidth, worldHeight);
    SDL_RenderPresent(renderer);
    SDL_UpdateWindowSurface(window);

    // Read event
    if (SDL_PollEvent(& event)) 
        if (event.type == SDL_QUIT) 
            isquit = 1;
    
    // Stop in iteration 0
    printf ("Initial state of the world (iteration 0)\n");	    

    if(!autoMode){
        printf("Press Enter to continue...");
        while((ch = getchar()) != '\n');
    }

    int size;
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int num_workers = size - 1;

    tWorker * workers = NULL;
    
    if(distModeStatic){ //MODO ESTÁTICO - La cantidad de datos a procesar por cada worker se fija antes de enviarlos

        workers = (tWorker*) malloc(num_workers * sizeof(tWorker));

        int n_filas = worldHeight / num_workers;
        int resto = worldHeight % num_workers;

        workers[0].init_row = 0;
        workers[0].num_rows = n_filas;

        for(int i = 1; i < num_workers; i++){
            workers[i].init_row = workers[i-1].init_row + workers[i-1].num_rows;
            if(i < num_workers - resto)
                workers[i].num_rows = n_filas;
            else
                workers[i].num_rows = n_filas + 1; 
        }
    }


    struct timeval start, stop;
    int last_cataclysm = 0;

    for(int iter = 1; iter <= totalIterations && !isquit; iter++){

		printf ("Processing iteration %d: ", iter);

        SDL_SetRenderDrawColor(renderer, 0x00, 0x00, 0x00, 0x00);
        SDL_RenderClear(renderer);

        gettimeofday(&start, NULL);        
        if(distModeStatic){

            int active_workers = 0;
            for(int i = 0; i < num_workers; i++){

                if(workers[i].num_rows > 0){

                    unsigned short* top;
                    unsigned short* area;
                    unsigned short* bottom;

                    if(workers[i].init_row == 0)
                        top = currentWorld + (worldWidth * (worldHeight - 1));
                    else
                        top = currentWorld + (worldWidth * (workers[i].init_row - 1));
                    
                    area = currentWorld + (worldWidth * workers[i].init_row);

                    if((workers[i].init_row + workers[i].num_rows - 1) == worldHeight - 1)
                        bottom = currentWorld + (worldWidth * 0);
                    else
                        bottom = currentWorld + (worldWidth * (workers[i].init_row + workers[i].num_rows));

                    int numRowsArea = workers[i].num_rows;
                    MPI_Send(&numRowsArea, 1, MPI_INT, i+1, 0, MPI_COMM_WORLD);
                    int initRow = workers[i].init_row;
                    MPI_Send(&initRow, 1, MPI_INT, i+1, 1, MPI_COMM_WORLD);

                    MPI_Send(top, worldWidth, MPI_UNSIGNED_SHORT, i+1, 2, MPI_COMM_WORLD);
                    MPI_Send(area, worldWidth * numRowsArea, MPI_UNSIGNED_SHORT, i+1, 3, MPI_COMM_WORLD);
                    MPI_Send(bottom, worldWidth, MPI_UNSIGNED_SHORT, i+1, 4, MPI_COMM_WORLD);

                    active_workers++;
                } 

                for(int i = 0; i < active_workers; i++){

                    int numRowsArea;
                    MPI_Recv(&numRowsArea, 1, MPI_INT, MPI_ANY_SOURCE, 0, MPI_COMM_WORLD, &status);
                    int initRow;
                    MPI_Recv(&initRow, 1, MPI_INT, status.MPI_SOURCE, 1, MPI_COMM_WORLD, &status);

                    unsigned short * result = newWorld + (worldWidth * initRow);
                    MPI_Recv(result, worldWidth * numRowsArea, MPI_UNSIGNED_SHORT, status.MPI_SOURCE, 2, MPI_COMM_WORLD, &status);

                    drawWorld(currentWorld, newWorld, renderer, initRow, initRow + numRowsArea - 1, worldWidth, worldHeight);

                } 
            }

        }
        else{

            int nextRow = 0;
            int active_workers = 0;

            int i = 0;
            while (i < num_workers && nextRow < worldHeight){

                int numRowsArea;
                int initRow = nextRow;
                if(worldHeight - nextRow < grainSize)
                    numRowsArea = worldHeight - nextRow;
                else
                    numRowsArea = grainSize;

                unsigned short* top;
                unsigned short* area;
                unsigned short* bottom;

                if(initRow == 0)
                    top = currentWorld + (worldWidth * (worldHeight - 1));
                else
                    top = currentWorld + (worldWidth * (initRow - 1));
                
                area = currentWorld + (worldWidth * initRow);

                if((initRow + numRowsArea - 1) == worldHeight - 1)
                    bottom = currentWorld + (worldWidth * 0);
                else
                    bottom = currentWorld + (worldWidth * (initRow + numRowsArea));

                
                MPI_Send(&numRowsArea, 1, MPI_INT, i+1, 0, MPI_COMM_WORLD);
                MPI_Send(&initRow, 1, MPI_INT, i+1, 1, MPI_COMM_WORLD);

                MPI_Send(top, worldWidth, MPI_UNSIGNED_SHORT, i+1, 2, MPI_COMM_WORLD);
                MPI_Send(area, worldWidth * numRowsArea, MPI_UNSIGNED_SHORT, i+1, 3, MPI_COMM_WORLD);
                MPI_Send(bottom, worldWidth, MPI_UNSIGNED_SHORT, i+1, 4, MPI_COMM_WORLD);

                nextRow = initRow + numRowsArea;
                active_workers++;

                i++;
            }

            while(active_workers > 0){

                int numRowsArea;
                int initRow;

                MPI_Recv(&numRowsArea, 1, MPI_INT, MPI_ANY_SOURCE, 0, MPI_COMM_WORLD, &status);
                MPI_Recv(&initRow, 1, MPI_INT, status.MPI_SOURCE, 1, MPI_COMM_WORLD, &status);

                unsigned short * result = newWorld + (worldWidth * initRow);
                MPI_Recv(result, worldWidth * numRowsArea, MPI_UNSIGNED_SHORT, status.MPI_SOURCE, 2, MPI_COMM_WORLD, &status);

                drawWorld(currentWorld, newWorld, renderer, initRow, initRow + numRowsArea - 1, worldWidth, worldHeight);

                active_workers--;

                if(nextRow < worldHeight){ //si aún quedan filas del tablero por tratar

                    initRow = nextRow;

                    if(worldHeight - nextRow < grainSize)
                        numRowsArea = worldHeight - nextRow;
                    else
                        numRowsArea = grainSize;

                    unsigned short* top;
                    unsigned short* area;
                    unsigned short* bottom;

                    if(initRow == 0)
                        top = currentWorld + (worldWidth * (worldHeight - 1));
                    else
                        top = currentWorld + (worldWidth * (initRow - 1));
                    
                    area = currentWorld + (worldWidth * initRow);

                    if((initRow + numRowsArea - 1) == worldHeight - 1)
                        bottom = currentWorld + (worldWidth * 0);
                    else
                        bottom = currentWorld + (worldWidth * (initRow + numRowsArea));

                    
                    MPI_Send(&numRowsArea, 1, MPI_INT, i+1, 0, MPI_COMM_WORLD);
                    MPI_Send(&initRow, 1, MPI_INT, i+1, 1, MPI_COMM_WORLD);

                    MPI_Send(top, worldWidth, MPI_UNSIGNED_SHORT, i+1, 2, MPI_COMM_WORLD);
                    MPI_Send(area, worldWidth * numRowsArea, MPI_UNSIGNED_SHORT, i+1, 3, MPI_COMM_WORLD);
                    MPI_Send(bottom, worldWidth, MPI_UNSIGNED_SHORT, i+1, 4, MPI_COMM_WORLD);

                    nextRow = initRow + numRowsArea;
                    active_workers++;                    

                }

            }

        }

        // Cataclismo
        if(((iter - last_cataclysm) > ITER_CATACLYSM) && (rand() % 100 < PROB_CATACLYSM)){

            printf("Se ha producido un cataclismo!\n");
            last_cataclysm = iter;
            int col = (worldWidth / 2);

            for(int i = 0; i < worldHeight; i++){
                tCoordinate aux_c;
                aux_c.col = col;
                aux_c.row = i;
                setCellAt(&aux_c, newWorld, worldWidth, CELL_EMPTY);
                setCellAt(&aux_c, currentWorld, worldWidth, CELL_CATACLYSM);

            }

            int row = (worldHeight / 2);

            for(int i = 0; i < worldWidth; i++){
                tCoordinate aux_c;
                aux_c.col = i;
                aux_c.row = row;
                setCellAt(&aux_c, newWorld, worldWidth, CELL_EMPTY);
                setCellAt(&aux_c, currentWorld, worldWidth, CELL_CATACLYSM);

            } 

            drawWorld(currentWorld, newWorld, renderer, 0, worldHeight - 1, worldWidth, worldHeight);

        }

        gettimeofday(&stop, NULL);  
		printf ("%f seconds\n", (double) ((stop.tv_sec - start.tv_sec) * 1000000 + stop.tv_usec - start.tv_usec)/1000000.0);

        SDL_RenderPresent(renderer);
        SDL_UpdateWindowSurface(window);

        clearWorld(currentWorld, worldWidth, worldHeight);

        //Intercambiar punteros
        unsigned short * aux;
        aux = currentWorld;
        currentWorld = newWorld;
        newWorld = aux;

        // Read event
        if (SDL_PollEvent(& event)) 
            if (event.type == SDL_QUIT) 
                isquit = 1;			
        
        if (!autoMode && !isquit){
            printf ("Press Enter to continue...");
            while((ch = getchar()) != '\n');
        }
			

    }

    int numRowsArea = END_PROCESSING;

    for(int i = 0; i < num_workers; i++){
        MPI_Send(&numRowsArea, 1, MPI_INT, i+1, 0, MPI_COMM_WORLD);
    }


    if(outputFile != NULL){
        saveImage(renderer, outputFile, worldWidth * CELL_SIZE, worldHeight * CELL_SIZE);
        printf("Se ha guardado la imagen de la ultima iteracion en %s\n", outputFile);
    }

    free(currentWorld);
    free(newWorld);
    free(workers);


}

