#include "soapH.h"
#include "game.h"
#include "conecta3x3.nsmap"
#include <pthread.h>

/** Maximum number of active games in the server */
#define MAX_GAMES 5

/** Flag to enable debugging */
#define DEBUG_SERVER 1

/** Type for game status */
typedef enum {gameEmpty, gameWaitingPlayer, gameReady} tGameState;

/**
 * Struct that contains a game for the players
 */
typedef struct game{

    pthread_mutex_t m;
	pthread_cond_t cond;
	conecta3x3ns__tMessage player1;
	conecta3x3ns__tMessage player2;
	conecta3x3ns__tMessage player3;
	tGameState state;
	xsd__string board;
	conecta3x3ns__tPlayer currentPlayer;
	int num_players;
	int isVictory;
    
}tGame;

/** Array with games */
tGame games[MAX_GAMES];



/**
 * Initializes server structures
 * @param soap Soap environment
 */
void initServerStructures (struct soap *soap);

/**
 * Calculates the next player
 *
 * @param currentPlayer Current player
 * @return Player that is currently awaiting.
 */
conecta3x3ns__tPlayer calculateNextPlayer (conecta3x3ns__tPlayer currentPlayer);

/**
 * Calculates a random player to start the game
 *
 * @return Player that starts the game.
 */
conecta3x3ns__tPlayer calculateRandomPlayer ();


/**
 * Search for a game.
 *
 * This function returns a number between [0-MAX_GAMES] if there
 * exists an empty game, or ERROR_SERVER_FULL in other case.
 */
int searchEmptyGame ();

/**
 * Thread function to process client requests
 */
void *processRequest(void*);





void initServerStructures (struct soap *soap){

	if (DEBUG_SERVER)
		printf ("Initializing...\n");

	// Init seed
	srand (time(NULL));

	int turno = 0;

	// Init each game
	for (int i=0; i<MAX_GAMES; i++){

		pthread_mutex_init(&games[i].m, NULL);
		pthread_cond_init(&games[i].cond, NULL);

		games[i].board = (char*) malloc(BOARD_HEIGHT * BOARD_WIDTH + 1);
		games[i].player1.msg = (char*) malloc(STRING_LENGTH);
		games[i].player2.msg = (char*) malloc(STRING_LENGTH);
		games[i].player3.msg = (char*) malloc(STRING_LENGTH);

		games[i].state = 0;
		games[i].num_players = 0;
		games[i].isVictory = FALSE;

		initBoard(games[i].board);
		games[i].currentPlayer = calculateRandomPlayer();

		turno = games[i].currentPlayer;
	
	}

	printf("Player %d starts playing!\n", turno + 1);

}

conecta3x3ns__tPlayer calculateNextPlayer (conecta3x3ns__tPlayer currentPlayer){

	conecta3x3ns__tPlayer nextPlayer;

	if(currentPlayer == 0) //player1
		nextPlayer = 1;
	else if(currentPlayer == 1) //player2
		nextPlayer = 2;
	else if(currentPlayer == 2) //player3
		nextPlayer = 0;

	return nextPlayer;

}

conecta3x3ns__tPlayer calculateRandomPlayer (){

	srand((unsigned int)time(NULL));

	conecta3x3ns__tPlayer player = rand() % 3;

	return player;
	
}

int searchEmptyGame (){

   for(int i = 0; i < MAX_GAMES; i++){

	   if(games[i].num_players == 0) return i;

   }
}

void copyGameStatusStructure (conecta3x3ns__tBlock* status, char* message, char* board, int newCode){

	// Copy the message
	strcpy ((status->msgStruct).msg, message);
	(status->msgStruct).__size = strlen ((status->msgStruct).msg) + 1;

	// Copy the board, only if it is not NULL
	if (board == NULL){
		status->board = NULL;
		status->__size = 0;
	}
	else{
		strncpy (status->board, board, BOARD_WIDTH*BOARD_HEIGHT);
		status->__size = BOARD_WIDTH*BOARD_HEIGHT;
	}

	// Set the new code
	status->code = newCode;
}

int conecta3x3ns__register (struct soap *soap, conecta3x3ns__tMessage playerName, int* code){

	int hayHueco = FALSE;

	tGameState game_state;

	for(int i = 0; i < MAX_GAMES; i++){


		pthread_mutex_lock(&games[i].m);

		tGameState state = games[i].state;

		if(state == gameReady){ 

			pthread_mutex_unlock(&games[i].m);

		}
		else if(state == gameEmpty || state == gameWaitingPlayer){

			if(playerName.msg != NULL){

				if((games[i].num_players > 0 && strcmp(playerName.msg,games[i].player1.msg) == 0) || //Si el nombre está repetido
				(games[i].num_players > 1 && strcmp(playerName.msg,games[i].player2.msg) == 0) ||
				(games[i].num_players > 2 && strcmp(playerName.msg,games[i].player3.msg) == 0)){

					*code = ERROR_NAME_REPEATED;
					pthread_mutex_unlock(&games[i].m);
					return SOAP_OK;

				}
				else{

					hayHueco = TRUE;

					if(games[i].num_players == 0){
						strcpy(games[i].player1.msg,playerName.msg);
						games[i].player1.__size = playerName.__size;
					}
					else if(games[i].num_players == 1){
						strcpy(games[i].player2.msg,playerName.msg);
						games[i].player2.__size = playerName.__size;
					}
					else if(games[i].num_players == 2){
						strcpy(games[i].player3.msg,playerName.msg);
						games[i].player3.__size = playerName.__size;
					}

					games[i].num_players++;

					if(games[i].num_players == 3){
						games[i].state = gameReady;
					}
					else{
						games[i].state = gameWaitingPlayer;
					}

					*code = i;
					pthread_mutex_unlock(&games[i].m);
					return SOAP_OK;
				}
				
			}
			

		}
	}

	if(!hayHueco){

		*code = ERROR_SERVER_FULL;

	}

	return SOAP_OK;

}

int conecta3x3ns__getStatus (struct soap *soap, conecta3x3ns__tMessage playerName, int gameId, conecta3x3ns__tBlock *block){

	pthread_mutex_lock(&games[gameId].m);

	block->msgStruct.msg = (char*)soap_malloc(soap, STRING_LENGTH);
	memset(block->msgStruct.msg, 0,STRING_LENGTH);

	block->board = (char*)soap_malloc(soap, BOARD_WIDTH*BOARD_HEIGHT + 1);
	memset(block->board, 0,BOARD_WIDTH*BOARD_HEIGHT + 1);


	if(strcmp(playerName.msg, games[gameId].player1.msg) != 0 && 	//Si el jugador NO pertenece a la partida
		strcmp(playerName.msg, games[gameId].player2.msg) != 0 && 
		strcmp(playerName.msg, games[gameId].player3.msg) != 0){

		copyGameStatusStructure (block, "Player not found in the game\n", games[gameId].board, ERROR_PLAYER_NOT_FOUND);
		pthread_mutex_unlock(&games[gameId].m);

		return SOAP_OK;

	}

	//¿Quién tiene el turno?
	conecta3x3ns__tPlayer turno;

	if(strcmp(playerName.msg, games[gameId].player1.msg) == 0)
		turno = 0;
	else if(strcmp(playerName.msg, games[gameId].player2.msg) == 0)
		turno = 1;
	else if(strcmp(playerName.msg, games[gameId].player3.msg) == 0)
		turno = 2;


	while(turno != games[gameId].currentPlayer && games[gameId].state != gameEmpty) 
		pthread_cond_wait(&games[gameId].cond, &games[gameId].m);

	if(games[gameId].state == gameEmpty){

		if(games[gameId].isVictory)
			copyGameStatusStructure(block, "Sorry, try again! You have lost the game!\n", games[gameId].board, GAMEOVER_LOSE);
		else
			copyGameStatusStructure(block, "Draw! None won the game!\n", games[gameId].board, GAMEOVER_DRAW);

	}
	else{

		copyGameStatusStructure(block, "Its your turn! Please move.\n", games[gameId].board, TURN_MOVE);

	}

	pthread_mutex_unlock(&games[gameId].m);

	return SOAP_OK;

}

int conecta3x3ns__insertChip (struct soap *soap, conecta3x3ns__tMessage playerName, int gameId, int column, conecta3x3ns__tBlock *block){

	pthread_mutex_lock(&games[gameId].m);

	block->msgStruct.msg = (char*)soap_malloc(soap, STRING_LENGTH);
	memset(block->msgStruct.msg, 0,STRING_LENGTH);

	block->board = (char*)soap_malloc(soap, BOARD_WIDTH*BOARD_HEIGHT + 1);
	memset(block->board, 0,BOARD_WIDTH*BOARD_HEIGHT + 1);

	if(strcmp(playerName.msg, games[gameId].player1.msg) != 0 && 	//Si el jugador NO pertenece a la partida
		strcmp(playerName.msg, games[gameId].player2.msg) != 0 && 
		strcmp(playerName.msg, games[gameId].player3.msg) != 0){

		copyGameStatusStructure (block, "This player is not part of this game.\n", games[gameId].board, ERROR_PLAYER_NOT_FOUND);
		pthread_mutex_unlock(&games[gameId].m);

		printf("%s is not part of this game\n", playerName.msg);

		return SOAP_OK;

	}

	//¿Quién tiene el turno?
	conecta3x3ns__tPlayer turno;

	if(strcmp(playerName.msg, games[gameId].player1.msg) == 0)
		turno = 0;
	else if(strcmp(playerName.msg, games[gameId].player2.msg) == 0)
		turno = 1;
	else if(strcmp(playerName.msg, games[gameId].player3.msg) == 0)
		turno = 2;

	conecta3x3ns__tMove move = checkMove(games[gameId].board, column);

	if(move == fullColumn_move){
		copyGameStatusStructure (block, "No valid movement. This column is full.\n", games[gameId].board, TURN_MOVE);
		pthread_mutex_unlock(&games[gameId].m);
		return SOAP_OK;
	}

	insertChip(games[gameId].board, turno, column);

	if(checkWinner(games[gameId].board, turno)){

		games[gameId].state = gameEmpty;
		games[gameId].isVictory = TRUE;
		copyGameStatusStructure(block, "Congratulations! You have won the game!\n", games[gameId].board, GAMEOVER_WIN);
		pthread_cond_broadcast(&games[gameId].cond);
		pthread_mutex_unlock(&games[gameId].m);
		return SOAP_OK;

	}
	else{

		if(isBoardFull(games[gameId].board)){

			games[gameId].state = gameEmpty;
			copyGameStatusStructure(block, "Draw! None won the game!\n", games[gameId].board, GAMEOVER_DRAW);
			pthread_cond_broadcast(&games[gameId].cond);
			pthread_mutex_unlock(&games[gameId].m);
			return SOAP_OK;			

		}
		else{

			copyGameStatusStructure(block, "Your rival is thinking... please, wait!\n", games[gameId].board, TURN_WAIT);
			games[gameId].currentPlayer = calculateNextPlayer(turno);

			printf("He insertado la ficha correctamente\n");

			pthread_cond_broadcast(&games[gameId].cond);
			pthread_mutex_unlock(&games[gameId].m);
			return SOAP_OK;	

		}

	}

}




void *processRequest(void *soap){

	pthread_detach(pthread_self());

	if (DEBUG_SERVER)
		printf ("Processing a new request...\n");

	soap_serve((struct soap*)soap);
	soap_destroy((struct soap*)soap);
	soap_end((struct soap*)soap);
	soap_done((struct soap*)soap);
	free(soap);

	return NULL;
}

int main(int argc, char **argv){ 

	struct soap soap;
	struct soap *tsoap;
	pthread_t tid;
	int port;
	SOAP_SOCKET m, s;

		// Init soap environment
		soap_init(&soap);

		// Configure timeouts
		soap.send_timeout = 60; // 60 seconds
		soap.recv_timeout = 60; // 60 seconds
		soap.accept_timeout = 3600; // server stops after 1 hour of inactivity
		soap.max_keep_alive = 100; // max keep-alive sequence

		initServerStructures(&soap);

		// Get listening port
		port = atoi(argv[1]);

		// Bind
		m = soap_bind(&soap, NULL, port, 100);

		if (!soap_valid_socket(m)){
			exit(1);
		}

		printf("Server is ON!\n");

		while (TRUE){

			// Accept a new connection
			s = soap_accept(&soap);

			// Socket is not valid :(
			if (!soap_valid_socket(s)){

				if (soap.errnum){
					soap_print_fault(&soap, stderr);
					exit(1);
				}

				fprintf(stderr, "Time out!\n");
				break;
			}

			// Copy the SOAP environment
			tsoap = soap_copy(&soap);

			if (!tsoap){
				printf ("SOAP copy error!\n");
				break;
			}

			// Create a new thread to process the request
			pthread_create(&tid, NULL, (void*(*)(void*))processRequest, (void*)tsoap);
		}

	// Detach SOAP environment
	soap_done(&soap);
	return 0;
}
