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

	/*switch(player){
		case PLAYER1: return player1socket;
		case PLAYER2: return player2socket;
		case PLAYER3: return player3socket;
		default: return -1;
	}*/
	
}

/**
 * Gets the next player to move.
 *
 * @param currentPlayer Current player
 * @return Next player
 */
tPlayer getNextPlayer (tPlayer currentPlayer){

	/*if(currentPlayer == PLAYER1) return PLAYER2;
	if(currentPlayer == PLAYER2) return PLAYER3;
	return PLAYER1;*/
	
}

void *threadProcessing(void *threadArgs){

	tThreadArgs *args = (tThreadArgs*) threadArgs;
	
	int socketP1 = args->socketPlayer1;
	int socketP2 = args->socketPlayer2;
	int socketP3 = args->socketPlayer3;
	
	free(args);
	
	//TODO: Bucle principal de la partida
	/**Iniciar tBoard, pedir movimientos, notificar tableros y comprobar win o empate*/
	tBoard board;
    initBoard(&board); //Inicializa las casillas vacías

    /*tPlayer currentPlayer = PLAYER1;
    int gameFinished = 0;*/

    // 1. Notificar inicio de partida y asignar rol inicial si procede
    /** (según los códigos numéricos definidos en game.h)*/

    // 2. Bucle principal de la partida
    /*while (!gameFinished) {
        int currentSocket = getSocketPlayer(currentPlayer, s1, s2, s3);
        
        // A) Enviar el tablero actualizado a LOS TRES clientes
        sendBoardToClient(s1, board);
        sendBoardToClient(s2, board);
        sendBoardToClient(s3, board);

        // B) Solicitar movimiento al jugador que le toca
        /** Notificamos a los otros dos que esperen*/
        /*sendCodeToClient(currentSocket, TURN_YOURS); // Código para indicar "te toca mover"
        
        int validMove = 0;
        unsigned int column;

        // C) Bucle de validación de movimiento EN EL SERVIDO
        while (!validMove) {
            column = receiveMoveFromPlayer(currentSocket);

            // La lógica de verificación está 100% en el servidor:
            if (column >= BOARD_WIDTH) {
                sendMessageToPlayer(currentSocket, "ERROR: Columna fuera de rango. Intenta de nuevo.\n");
                sendCodeToClient(currentSocket, TURN_INVALID_MOVE);
            } else if (isColumnFull(board, column)) {
                sendMessageToPlayer(currentSocket, "ERROR: La columna está llena. Intenta de nuevo.\n");
                sendCodeToClient(currentSocket, TURN_INVALID_MOVE);
            } else {
                validMove = 1; // Movimiento correcto
            }
        }

        /** D) Aplicar el movimiento en el tablero*/
        /*insertChip(&board, column, currentPlayer);

        // E) Comprobar condición de victoria o empate
        if (checkWinner(board, currentPlayer)) {
            // Notificar quién ha ganado y terminar
            sendCodeToClient(currentSocket, GAMEOVER_WIN);
            gameFinished = 1;
        } else if (isBoardFull(board)) {
            // Notificar empate
            gameFinished = 1;
        } else {
            // Pasar al siguiente jugador
            currentPlayer = getNextPlayer(currentPlayer);
        }
    }
	
	close(socketP1);
	close(socketP2);
	close(socketP3);
	
	pthread_exit(NULL);*/
	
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


		//Check arguments
		if (argc != 2) {
			fprintf(stderr,"ERROR wrong number of arguments\n");
			fprintf(stderr,"Usage:\n$>%s port\n", argv[0]);
			exit(1);
		}
		
		port = atoi(argv[1]);
		
		//Creamos el socket del servidor
		socketfd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
		if(socketfd < 0){
			perror("ERROR OPENING SOCKET");
			exit(1);
		}
		
		//configuramos la direccion del server
		memset(&serverAddress, 0, sizeof(serverAddress));
		serverAddress.sin_family = AF_INET;
		serverAddress.sin_addr.s_addr = INADDR_ANY;
		serverAddress.sin_port = htons(port);
		
		//Hacemos Bind del socket al puerto
		if(bind(socketfd, (struct sockaddr *) &serverAddress, sizeof(serverAddress)) < 0){
			perror("ERROR on binding");
			close(socketfd);
			exit(1);
		}
		
		//Hacemos listen del socket
		listen(socketfd, 10);
		printf("Servidorlisto en el puerto %d. Esperando jugadores...\n", port);
		
		
		//Bucle infinito para emparejar jugadores de 3 en 3

		while(1){
			clientLength = sizeof(struct sockaddr_in);
			
			//Accept Jugador 1
			socketPlayer1 = accept(socketfd, (struct sockaddr *) &player1Address, &clientLength);
			if(socketPlayer1 < 0) { perror("ERROR on accept P1"); continue;}
			printf("Jugador 1 conectado.\n", port);
			
			
			//Accept Jugador 2
			socketPlayer2 = accept(socketfd, (struct sockaddr *) &player2Address, &clientLength);
			if(socketPlayer2 < 0) { perror("ERROR on accept P2"); continue;}
			//printf("Jugador 2 conectado.\n");
			
			//Accept Jugador 3
			socketPlayer3 = accept(socketfd, (struct sockaddr *) &player3Address, &clientLength);
			if(socketPlayer3 < 0) { perror("ERROR on accept P3"); continue;}
			//printf("Jugador 3 conectado.\n");
			
			//Preparar argumentos para el thread
			threadArgs = (tThreadArgs *) malloc(sizeof(tThreadArgs));
			threadArgs->socketPlayer1 = socketPlayer1;
			threadArgs->socketPlayer2 = socketPlayer2;
			threadArgs->socketPlayer3 = socketPlayer3;
			
			//Creamos el thread para partida de 3 players
			if(pthread_create(&threadID, NULL, threadProcessing, (void *) threadArgs) != 0){
				perror("ERROR creating thread");
				free(threadArgs);
			}else{
				//Desacoplar el thread para evitar fuga de recursos cuando termine
				pthread_detach(threadID);
				printf("Partida iniciada en un nuevo thread.\n", port);
			}
		}
		close(socketfd);
		return 0;
		
    
    



	

			
}
