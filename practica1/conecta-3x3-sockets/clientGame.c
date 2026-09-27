#include "game.h"

/**
 * Sends a message to the server. This includes the length of the message and the message itself
 * @param socketServer Socket descriptor
 * @param message Message to be sent
 */
void sendMessageToServer (int socketServer, char* message){

	int msgLength = strlen(message);

	if(send(socketServer, &msgLength, sizeof(msgLength), 0) < 0)
		showError("ERROR while writing length to the socket");

	if(send(socketServer, message, msgLength, 0) < 0)
		showError("ERROR while writing message to the socket");
}

/**
 * Receives a message from the server. This includes the length of the message and the message itself
 * @param socketServer Socket descriptor
 * @param message Message to be received
 */
void receiveMessageFromServer (int socketServer, char* message){

	unsigned int msgLength;

	if(recv(socketServer, &msgLength, sizeof(msgLength), 0) < 0)
		showError("ERROR while reading length from the socket");

	memset(message, 0, STRING_LENGTH);

	if(recv(socketServer, message, msgLength, 0) < 0)
		showError("ERROR while reading message from the socket");
}


/**
 * Receives a board from the server.
 * @param socketServer Socket descriptor
 * @param board Board of the game
 */
void receiveBoard (int socketServer, tBoard board){

	memset(board, 0, BOARD_WIDTH * BOARD_HEIGHT);

	if(recv(socketServer, board, BOARD_WIDTH * BOARD_HEIGHT, 0) < 0)
		showError("ERROR while reading board from the socket");
}


/**
 * Receives a code from the server.
 * @param socketServer Socket descriptor
 * @return Code
 */
unsigned int receiveCode (int socketServer){

	unsigned int code;

	if(recv(socketServer, &code, sizeof(code), 0) < 0){
		showError("ERROR while reading code from the socket");
		return -1;
	}

	return code;
}

/**
 * Reads a move entered by the player
 * @return A number between [0-BOARD_WIDTH] that represents the column where the chip is going to be inserted
 */
unsigned int readMove (){

	int i, isValid, column;
	tString enteredMove;

		// Init...
		column = 0;

		// While player does not enter a correct move...
		do{

			// Init...
			bzero (enteredMove, STRING_LENGTH);
			isValid = TRUE;

			// Show input message
			printf ("Enter a move [0-%d]:", BOARD_WIDTH-1);

			// Read move
			fgets(enteredMove, STRING_LENGTH-1, stdin);

			// Remove new-line char
			enteredMove[strlen(enteredMove)-1] = 0;

			// Check if each character is a digit
			for (i=0; i<strlen(enteredMove) && isValid; i++){

				if (!isdigit(enteredMove[i]))
					isValid = FALSE;
			}

			// Entered move is not a number
			if (!isValid){
				printf ("Entered move is not correct. It must be a number between [0-%d]\n", BOARD_WIDTH-1);
			}

			// Entered move is a number...
			else{

				// Conver entered text to an int
				column = atoi (enteredMove);
			}

		}while (!isValid);

	return ((unsigned int) column);
}

/**
 * Sends a move to the server.
 * @param socketServer Socket descriptor
 * @param move A number between [0-6] that represents the column where the chip is going to be inserted
 */
void sendMoveToServer (int socketServer, unsigned int move){

	if(send(socketServer, &move, sizeof(move), 0) < 0)
		showError("ERROR while writing move to the socket");
}


int main(int argc, char *argv[]){

	int socketfd;						/** Socket descriptor */
	unsigned int port;					/** Port number (server) */
	struct sockaddr_in server_address;	/** Server address structure */
	char* serverIP;						/** Server IP */
    tString playerName;                    /** Name of the player */
	tString rival1, rival2;
	tString state_message;
	tBoard board;

		// Check arguments!
		if (argc != 3){
			fprintf(stderr,"ERROR wrong number of arguments\n");
			fprintf(stderr,"Usage:\n$>%s serverIP port\n", argv[0]);
			exit(0);
		}

		// Get the server address
		serverIP = argv[1];

		// Get the port
		port = atoi(argv[2]);

		// Create socket
		socketfd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

		// Check if the socket has been successfully created
		if(socketfd < 0)
			showError("ERROR while opening socket");

		// Fill server address structure
		server_address.sin_family = AF_INET;
		server_address.sin_port = htons(port);
		server_address.sin_addr.s_addr = inet_addr(serverIP);

		// Connect with server
		unsigned int addrLength = sizeof(server_address);
		if(connect(socketfd, (struct sockaddr*) &server_address, addrLength) < 0)
			showError("ERROR while connecting with server");

		printf("Connection established with server!\n");

		// Init player's name
		do{
			memset(playerName, 0, STRING_LENGTH);
			printf ("Enter player name:");
			fgets(playerName, STRING_LENGTH-1, stdin);

			// Remove '\n'
			playerName[strlen(playerName)-1] = 0;

		}while (strlen(playerName) <= 2);

		sendMessageToServer(socketfd, playerName);

		receiveMessageFromServer(socketfd, rival1);
		receiveMessageFromServer(socketfd, rival2);
		
		printf("You are playing against %s and %s\n", rival1, rival2);

		printf("Game starts!\n");

		unsigned int code;
		unsigned int column;


		do{

			receiveMessageFromServer(socketfd, state_message);
			code = receiveCode(socketfd);
			receiveBoard(socketfd, board);

			printBoard(board, state_message);

			if(code == TURN_MOVE){
				column = readMove();
				sendMoveToServer(socketfd, column);
			}


		}while(code == TURN_MOVE || code == TURN_WAIT);


	// Close socket
	close (socketfd);
}
