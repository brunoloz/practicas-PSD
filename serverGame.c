#include "game.h"
#include <pthread.h>

/**
 * Sends a message to the player. This includes the length of the message and the message itself
 * @param socketClient Socket descriptor
 * @param message Message to be sent
 */
void sendMessageToPlayer (int socketClient, char* message){
	
	int length = strlen(message);
	int netLength = htonl(length); //convertimos en endianness de red (para ordenar por bytes mas significativos)
	
	send(socketClient, &netLength, sizeof(netLength), 0); //enviamos longitud
	send(socketClient, message, length, 0); //enviamos mensaje
	
}

/**
 * Receives a message from the player. This includes the length of the message and the message itself
 * @param socketClient Socket descriptor
 * @param message Message to be received
 */
void receiveMessageFromPlayer (int socketClient, char* message){

	int netLength = 0;
	
	recv(socketClient, &netLength, sizeof(netLength), MSG_WAITALL); //Recibimos cuantos bytes mide el mensaje
	int length = ntohl(netLength); //convertimos en endianness de red (para ordenar por bytes mas significativos)
	
	recv(socketClient, message, length, MSG_WAITALL); //Recibinmnos los length bytes del texto
	message[length] = '\0'; //Terminador de cadena nulo

}

/**
 * Sends a code to the player.
 * @param socketClient Socket descriptor
 * @param code Code to be send
 */
void sendCodeToClient (int socketClient, unsigned int code){
	
	unsigned int netCode = htonl(code);
	send(socketClient, &netCode, sizeof(netCode), 0);

	
}

/**
 * Sends a board to the player.
 * @param socketClient Socket descriptor
 * @param board Board of the game
 */
void sendBoardToClient (int socketClient, tBoard board){

	send(socketClient, &board, sizeof(tBoard), 0); //al ser un array la enviamos directamente por el socket
	
}

/**
 * Receives a move from the player.
 * @param socketClient Socket descriptor
 * @return Move performed by the player
 */
unsigned int receiveMoveFromPlayer (int socketClient){

	unsigned int netMove = 0;
	recv(socketClient, &netMove, sizeof(netMove), MSG_WAITALL);
	
	return ntohl(netMove);
}

/**
 * Gets the socket of the current player
 *
 * @param player Current player
 * @param player1socket Socket that connects with player 1
 * @param player2socket Socket that connects with player 2
 * @param player3socket Socket that connects with player 3
 * @return Associated socket to player
 */
int getSocketPlayer (tPlayer player, int player1socket, int player2socket, int player3socket){

	switch(player){
		case player1: return player1socket;
		case player2: return player2socket;
		case player3: return player3socket;
		default: return -1;
	}
	
}

/**
 * Gets the next player to move.
 *
 * @param currentPlayer Current player
 * @return Next player
 */
tPlayer getNextPlayer (tPlayer currentPlayer){

	if(currentPlayer == player1) return player2;
	if(currentPlayer == player2) return player3;
	return player1;
	
}

void *threadProcessing(void *threadArgs){

	char message1[STRING_LENGTH];
	char message2[STRING_LENGTH];
	char message3[STRING_LENGTH];
	tBoard board;

	tThreadArgs *args = (tThreadArgs *) threadArgs;

	receiveMessageFromPlayer(args->socketPlayer1, message1);
	receiveMessageFromPlayer(args->socketPlayer2, message2);
	receiveMessageFromPlayer(args->socketPlayer3, message3);

	printf("Name of player 1 received: %s\n", message1);
	printf("Name of player 2 received: %s\n", message2);
	printf("Name of player 3 received: %s\n", message3);

	//Envío de los contricantes por el socket de cada jugador
	sendMessageToPlayer(args->socketPlayer1, message2);
	sendMessageToPlayer(args->socketPlayer1, message3);

	sendMessageToPlayer(args->socketPlayer2, message1);
	sendMessageToPlayer(args->socketPlayer2, message3);

	sendMessageToPlayer(args->socketPlayer3, message1);
	sendMessageToPlayer(args->socketPlayer3, message2);

	initBoard(board);

	tPlayer currentPlayer = player1;

	sendMessageToPlayer(args->socketPlayer1, "Its your turn. You play with:o ");
	sendCodeToClient(args->socketPlayer1, TURN_MOVE);
	sendBoardToClient(args->socketPlayer1, board);

	sendMessageToPlayer(args->socketPlayer2, "Your rival is thinking... please, wait! You play with:x ");
	sendCodeToClient(args->socketPlayer2, TURN_WAIT);
	sendBoardToClient(args->socketPlayer2, board);

	sendMessageToPlayer(args->socketPlayer3, "Your rival is thinking... please, wait! You play with:- ");
	sendCodeToClient(args->socketPlayer3, TURN_WAIT);
	sendBoardToClient(args->socketPlayer3, board);

	int isFinished = FALSE;

	while(!isFinished){

		int socketCurrentPlayer = getSocketPlayer(currentPlayer, args->socketPlayer1, args->socketPlayer2, args->socketPlayer3);

		unsigned int column = receiveMoveFromPlayer(socketCurrentPlayer);

		tMove move = insertChip(board, currentPlayer, column);

		if(move != OK_move){

			sendMessageToPlayer(socketCurrentPlayer, "Wrong move. Please enter a move again [0-4]:");
			sendCodeToClient(socketCurrentPlayer, TURN_MOVE);

		}
		else{


			if(checkWinner(board, currentPlayer)){

				isFinished = TRUE;
				sendMessageToPlayer(socketCurrentPlayer, "Congratulations! You have won the game!");
				sendCodeToClient(socketCurrentPlayer, GAMEOVER_WIN);
				sendBoardToClient(socketCurrentPlayer, board);

				currentPlayer = getNextPlayer(currentPlayer);
				socketCurrentPlayer = getSocketPlayer(currentPlayer, args->socketPlayer1, args->socketPlayer2, args->socketPlayer3);

				sendMessageToPlayer(socketCurrentPlayer, "Sorry, try again! You have lost the game!");
				sendCodeToClient(socketCurrentPlayer, GAMEOVER_LOSE);
				sendBoardToClient(socketCurrentPlayer, board);

				currentPlayer = getNextPlayer(currentPlayer);
				socketCurrentPlayer = getSocketPlayer(currentPlayer, args->socketPlayer1, args->socketPlayer2, args->socketPlayer3);

				sendMessageToPlayer(socketCurrentPlayer, "Sorry, try again! You have lost the game!");
				sendCodeToClient(socketCurrentPlayer, GAMEOVER_LOSE);
				sendBoardToClient(socketCurrentPlayer, board);

			}
			else if(isBoardFull(board)){

				isFinished = TRUE;
				sendMessageToPlayer(socketCurrentPlayer, "Draw! None won the game!");
				sendCodeToClient(socketCurrentPlayer, GAMEOVER_DRAW);
				sendBoardToClient(socketCurrentPlayer, board);

				currentPlayer = getNextPlayer(currentPlayer);
				socketCurrentPlayer = getSocketPlayer(currentPlayer, args->socketPlayer1, args->socketPlayer2, args->socketPlayer3);

				sendMessageToPlayer(socketCurrentPlayer, "Draw! None won the game!");
				sendCodeToClient(socketCurrentPlayer, GAMEOVER_DRAW);
				sendBoardToClient(socketCurrentPlayer, board);

				currentPlayer = getNextPlayer(currentPlayer);
				socketCurrentPlayer = getSocketPlayer(currentPlayer, args->socketPlayer1, args->socketPlayer2, args->socketPlayer3);

				sendMessageToPlayer(socketCurrentPlayer, "Draw! None won the game!");
				sendCodeToClient(socketCurrentPlayer, GAMEOVER_DRAW);
				sendBoardToClient(socketCurrentPlayer, board);

			}
			else{

				if(currentPlayer == player1)
					sendMessageToPlayer(socketCurrentPlayer, "Your rival is thinking... please, wait! You play with:o ");
				else if(currentPlayer == player2)
					sendMessageToPlayer(socketCurrentPlayer, "Your rival is thinking... please, wait! You play with:x ");
				else
					sendMessageToPlayer(socketCurrentPlayer, "Your rival is thinking... please, wait! You play with:- ");
				
				sendCodeToClient(socketCurrentPlayer, TURN_WAIT);
				sendBoardToClient(socketCurrentPlayer, board);

				currentPlayer = getNextPlayer(currentPlayer);
				socketCurrentPlayer = getSocketPlayer(currentPlayer, args->socketPlayer1, args->socketPlayer2, args->socketPlayer3);

				if(currentPlayer == player1){
					sendMessageToPlayer(socketCurrentPlayer, "Its your turn. You play with: o");
					sendCodeToClient(socketCurrentPlayer, TURN_MOVE);
					sendBoardToClient(socketCurrentPlayer, board);

					sendMessageToPlayer(args->socketPlayer2, "Your rival is thinking... please, wait! You play with:x ");
					sendCodeToClient(args->socketPlayer2, TURN_WAIT);
					sendBoardToClient(args->socketPlayer2, board);					

				}
				else if(currentPlayer == player2){
					sendMessageToPlayer(socketCurrentPlayer, "Its your turn. You play with: x");
					sendCodeToClient(socketCurrentPlayer, TURN_MOVE);
					sendBoardToClient(socketCurrentPlayer, board);					

					sendMessageToPlayer(args->socketPlayer3, "Your rival is thinking... please, wait! You play with:- ");
					sendCodeToClient(args->socketPlayer3, TURN_WAIT);
					sendBoardToClient(args->socketPlayer3, board);

				}
				else{
					sendMessageToPlayer(socketCurrentPlayer, "Its your turn. You play with: -");
					sendCodeToClient(socketCurrentPlayer, TURN_MOVE);
					sendBoardToClient(socketCurrentPlayer, board);

					sendMessageToPlayer(args->socketPlayer1, "Your rival is thinking... please, wait! You play with:o ");
					sendCodeToClient(args->socketPlayer1, TURN_WAIT);
					sendBoardToClient(args->socketPlayer1, board);					
				}
				
			}

		}

	}

	free(threadArgs);
	
	return NULL;


}

int main(int argc, char *argv[]){

	int socketfd;						/** Socket descriptor */
	struct sockaddr_in serverAddress;	/** Server address structure */
	unsigned int port;					/** Listening port */
	struct sockaddr_in player1Address;	/** Client address structure for player 1 */
	struct sockaddr_in player2Address;	/** Client address structure for player 2 */
	struct sockaddr_in player3Address;	/** Client address structure for player 3 */
	int socketPlayer1;					/** Socket descriptor for player 1 */
	int socketPlayer2;					/** Socket descriptor for player 2 */
	int socketPlayer3;					/** Socket descriptor for player 3 */
	unsigned int clientLength;			/** Length of client structure */
	tThreadArgs *threadArgs; 			/** Thread parameters */
	pthread_t threadID;					/** Thread ID */
	struct sockaddr_in clientAddress;



		// Check arguments
		if (argc != 2) {
			fprintf(stderr,"ERROR wrong number of arguments\n");
			fprintf(stderr,"Usage:\n$>%s port\n", argv[0]);
			exit(1);
		}
    
		port = atoi(argv[1]);

		socketfd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

		if(socketfd < 0){
			showError("ERROR while opening shocket");
		}

		memset(&serverAddress, 0, sizeof(serverAddress));

		serverAddress.sin_family = AF_INET;
		serverAddress.sin_port = htons(port);
		serverAddress.sin_addr.s_addr = htonl(INADDR_ANY);

		int addrLength = sizeof(serverAddress);

		int ret = bind(socketfd, (struct sockaddr*) &serverAddress, addrLength);

		if(ret < 0){
			showError("ERROR while binding");
		}

		listen(socketfd, 10);

		while(1){

			clientLength = sizeof(clientAddress);

			socketPlayer1 = accept(socketfd, (struct sockaddr*) &player1Address, &clientLength);

			if(socketPlayer1 < 0){
				showError("ERROR while accepting");
			}

			printf("Player 1 is connected!\n");

			
			socketPlayer2 = accept(socketfd, (struct sockaddr*) &player2Address, &clientLength);

			if(socketPlayer2 < 0){
				showError("ERROR while accepting");
			}

			printf("Player 2 is connected!\n");


			socketPlayer3 = accept(socketfd, (struct sockaddr*) &player3Address, &clientLength);

			if(socketPlayer3 < 0){
				showError("ERROR while accepting");
			}

			printf("Player 3 is connected!\n");

			//Empieza la partida

			pthread_attr_t attr;

			threadArgs = malloc(sizeof(tThreadArgs));

			if(pthread_attr_init(&attr) < 0)
				showError("ERROR while initializing thread attributes");
			
			/*if(pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_JOINABLE) < 0)
				showError("ERROR while setting thread configuration");
			*/

			threadArgs->socketPlayer1 = socketPlayer1;
			threadArgs->socketPlayer2 = socketPlayer2;
			threadArgs->socketPlayer3 = socketPlayer3;

			if(pthread_create(&threadID, &attr, threadProcessing, threadArgs) < 0)
				showError("ERROR while creating the thread");
		}


		
}