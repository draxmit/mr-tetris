#include<stdio.h>
#include<conio.h>
#include<stdlib.h>
#include<windows.h>
#include<ctype.h>
#include<unistd.h>
#include<time.h>
#include<math.h>

#define TABLE_SIZE 27

#define CONTAINER_HEIGHT 18
#define CONTAINER_WIDTH 28

#define GREEN "\x1b[92m"
#define YELLOW "\x1b[1;33m"
#define RED "\x1b[38;2;255;0;0m"
#define BLUE "\x1b[34m"
#define CYAN "\x1b[36m"
#define RESET "\x1b[0m"

#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#define DISABLE_NEWLINE_AUTO_RETURN 0x0008

typedef struct User{
	char username[21];
	char password[25];
	unsigned int score;
	unsigned int clearedRow;
	unsigned int totalBlock;
	User *next;
}User;

typedef struct Block{
	char tiles[6][7];
	unsigned int leftmost, rightmost;
	unsigned int top, bottom;
	unsigned int numTiles;
	Block *next, *prev;
} Block;

typedef struct nextBlock{
	char tiles[6][7];
	unsigned int leftmost, rightmost, top, bottom;
	unsigned int numTiles, color;
	nextBlock *next;
} nextBlock;

typedef struct Cell{
	char block;
	int color;
} Cell;

Block *blockListHead = NULL, *blockListTail = NULL;
nextBlock *nextBlockHead = NULL, *nextBlockTail = NULL;

User *tableHead[TABLE_SIZE] = { NULL }, *tableTail[TABLE_SIZE] = { NULL };

int userSize = 0;


void enableANSIEscapeCode(){
	HANDLE handleOut = GetStdHandle(STD_OUTPUT_HANDLE);
	DWORD consoleMode;
	GetConsoleMode( handleOut, &consoleMode);
	consoleMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
	consoleMode |= DISABLE_NEWLINE_AUTO_RETURN;
	SetConsoleMode( handleOut, consoleMode ); 
}

void hidecursor()
{
   HANDLE consoleHandle = GetStdHandle(STD_OUTPUT_HANDLE);
   CONSOLE_CURSOR_INFO info;
   info.dwSize = 100;
   info.bVisible = FALSE;
   SetConsoleCursorInfo(consoleHandle, &info);
}

int hash(char* key){
	if(key[0] >= 'a' && key[0] <= 'z') return key[0] - 'a';
	else if(key[0] >= 'A' && key[0] <= 'Z') return key[0] - 'A';
	else return 26;
}

void buffer(){
	for(int i = 7; i <= 30; i++) printf("\x1b[%d;0H\x1b[K", i);
	char message[41] = "\"Confront the challenges of learning and";
	char message2[34] = "outgrow the boundaries together.\"";
	
	printf("\x1b[15;9H");
	for(int i = 0; i < 40; i++){
		printf("%c", message[i]);
		Sleep(50);
	}
	
	printf("\x1b[16;13H");
	for(int i = 0; i < 33; i++){
		printf("%c", message2[i]);
		Sleep(50);
	}
	
	Sleep(3000);
	
	printf("\x1b[18;17HPress enter to continue..."); getchar();
}

void printLogo(const char *filetitle) 
{		 	
    FILE *file = fopen(filetitle, "r");
    if (!file) {
        printf("Error: Unable to open file %s\n", filetitle);
        return;
    }
    
    char ch;
    while ((ch = fgetc(file)) != EOF) {
        printf("%c", ch);
    }

    fclose(file);
}

User *create(char* username, char* password, unsigned int score, unsigned int clearedRow, unsigned int totalBlock){
	User *newUser = (User *)malloc(sizeof(User));
	
	strcpy(newUser->username, username);
	strcpy(newUser->password, password);
	newUser->score = score;
	newUser->clearedRow = clearedRow;
	newUser->totalBlock = totalBlock;
	newUser->next = NULL;
	
	return newUser;
}

void insert(char* username, char* password, unsigned int score, unsigned int clearedRow, unsigned int totalBlock){
	User *newUser = create(username, password, score, clearedRow, totalBlock);
	
	int index = hash(username);
	
	if(!tableHead[index]){
		tableHead[index] = tableTail[index] = newUser;
	}
	else if( tableHead[index]->score < score ){
		newUser->next = tableHead[index];
		tableHead[index] = newUser;
	}
	else if ( tableTail[index]->score >= score ){
		tableTail[index]->next = newUser;
		tableTail[index] = newUser;
	}
	else{
		User *curr = tableHead[index];
		while(curr){
			if(curr->next->score < score) break;
			curr = curr->next;
		}
		
		newUser->next = curr->next;
		curr->next = newUser;
	}
	
	userSize++;
}

User *pop(User* user){
	int index = hash(user->username);
	
	if(!tableHead[index]){
		return NULL;
	}
	else if(tableHead[index] == tableTail[index] && tableHead[index] == user){
		tableHead[index] = tableTail[index] = NULL;
		return user;
	}
	else if(tableHead[index] == user){
		tableHead[index] = tableHead[index]->next;
		return user;
	}
	else{
		User *curr = tableHead[index];
		while ( curr ){
			if(curr->next == user) break;
			curr = curr->next;
		}
		
		if(!curr) return NULL;
		else if(curr->next == tableTail[index]){
			curr->next = NULL;
			tableTail[index] = curr;
			return user;
		}
		else{
			curr->next = curr->next->next;
			return user;
		}
	}
}

Block *createBlock(char tiles[][7]) {
	Block *newBlock = (Block *)malloc(sizeof(Block));
	
	unsigned int leftMost = 5, rightMost = 0, numTiles = 0,
	top = 5, bottom = 0; 
	
	for(int i = 0; i < 6; i++){
		for(int j = 0; j < 6; j++){
			newBlock->tiles[i][j] = tiles[i][j];
			if(tiles[i][j] == '#'){
				numTiles++;
				if(j < leftMost) leftMost = j;
				if(j > rightMost) rightMost = j;
				if(i < top) top = i;
				if(i > bottom) bottom = i;
			}
		}
	}
	
	newBlock->leftmost = leftMost;
	newBlock->rightmost = rightMost;
	newBlock->top = top;
	newBlock->bottom = bottom;
	newBlock->numTiles = numTiles;
	newBlock->next = newBlock->prev = NULL;
	
	return newBlock;
}

nextBlock *createNextBlock(char tiles[][7]) {
	nextBlock *newNextBlock = (nextBlock *)malloc(sizeof(nextBlock));
	
	unsigned int leftMost = 5, rightMost = 0, numTiles = 0,
	top = 5, bottom = 0, color = 0;
	
	for(int i = 0; i < 6; i++){
		for(int j = 0; j < 6; j++){
			newNextBlock->tiles[i][j] = tiles[i][j];
			if(tiles[i][j] == '#'){
				numTiles++;
				if(j < leftMost) leftMost = j;
				if(j > rightMost) rightMost = j;
				if(i < top) top = i;
				if(i > bottom) bottom = i;
			}
		}
	}
	
	newNextBlock->leftmost = leftMost;
	newNextBlock->rightmost = rightMost;
	newNextBlock->top = top;
	newNextBlock->bottom = bottom;
	newNextBlock->next = NULL;
	newNextBlock->color = rand() % 5 + 1;
	
	return newNextBlock;
}

void insertDouble(Block *newBlock){
	if(!blockListHead){
		blockListHead = blockListTail = newBlock;
	}
	else if (blockListHead->numTiles > newBlock->numTiles){
		newBlock->next = blockListHead;
		blockListHead->prev = newBlock;
		blockListHead = newBlock;
	}
	else if (blockListTail->numTiles <= newBlock->numTiles){
		newBlock->prev = blockListTail;
		blockListTail->next = newBlock;
		blockListTail = newBlock;
	}
	else{
		Block *curr = blockListHead;
		while( curr ){
			if(curr->numTiles > newBlock->numTiles) break;
			curr = curr->next;
		}
		
		newBlock->prev = curr->prev;
		newBlock->next = curr;
		curr->prev->next = newBlock;
		curr->prev = newBlock;
	}
}

void insertCircular(nextBlock *newNextBlock){
	if(!nextBlockHead){
		nextBlockHead = nextBlockTail = newNextBlock;
		nextBlockTail->next = nextBlockHead;
	}
	else{
		nextBlockTail->next = newNextBlock;
		newNextBlock->next = nextBlockHead;
		nextBlockTail = newNextBlock;
	}
}

Block *popDouble(Block *toPop){
	if(!blockListHead){
		return NULL;
	}
	else if(blockListHead == blockListTail){
		Block *temp = blockListHead;
		blockListHead = blockListTail = NULL;
		return temp;
	}
	else if(blockListHead == toPop){
		Block *temp = blockListHead;
		blockListHead = blockListHead->next;
		blockListHead->prev = NULL;
		return temp;
	}
	else if(blockListTail == toPop){
		Block *temp = blockListTail;
		blockListTail = blockListTail->prev;
		blockListTail->next = NULL;
		return temp;
	}
	else{
		Block *curr = blockListHead;
		while ( curr ){
			if( curr == toPop ) break;
			curr = curr->next;
		}
		
		if(!curr) return NULL;
	
		curr->prev->next = curr->next;
		curr->next->prev = curr->prev;
		
		return curr;
	}
}

void clearBlockList(){
	if(!blockListHead){
		return;
	}
	else if(blockListHead == blockListTail){
		blockListHead = blockListTail = NULL;
		return;
	}
	else{
		Block *curr = blockListHead;
		while( curr ){
			Block *temp = curr;
			curr = curr->next;
			free(temp);
		}
		
		blockListHead = blockListTail = NULL;
	}
}

void clearNextBlockList(){
	if(!nextBlockHead){
		return;
	}
	else if(nextBlockHead == nextBlockTail){
		nextBlockHead = nextBlockTail = NULL;
		return;
	}
	else{
		nextBlock *curr = nextBlockHead;
		while( curr->next != nextBlockHead ){
			nextBlock *temp = curr;
			curr = curr->next;
			free(temp);
		}
		
		free(curr);
		
		nextBlockHead = nextBlockTail = NULL;
	}
}

void clearUserTable(){
	for(int i = 0; i < TABLE_SIZE; i++){
		User *curr = tableHead[i];
		while( curr ){
			User *temp = curr;
			curr = curr->next;
			free(temp);
		}
	}
}

nextBlock *popCircular(nextBlock *toPop){
	if(!nextBlockHead){
		return NULL;
	}
	else if( nextBlockHead == nextBlockTail){
		nextBlock *temp = nextBlockHead;
		nextBlockHead = nextBlockTail = NULL;
		return temp;
	}
	else if( nextBlockHead == toPop ){
		nextBlock *temp = nextBlockHead;
		nextBlockTail->next = nextBlockHead->next;
		nextBlockHead = nextBlockHead->next;
		return temp;	
	}
	else{
		nextBlock *curr = nextBlockHead;
		while ( curr != nextBlockTail ){
			if( curr->next == toPop ) break;
			curr = curr->next;
		}
		
		if(curr->next == nextBlockTail && curr->next != toPop) return NULL;
		else if(curr->next == nextBlockTail && curr->next == toPop){
			nextBlock *temp = nextBlockTail;
			curr->next = nextBlockHead;
			nextBlockTail = curr;
			return temp;
		}
		else{
			nextBlock *temp = curr->next;
			curr->next = curr->next->next;
			return temp;
		}
	}
}

void loadUser(){
	FILE* fp = fopen("user.txt", "r");
	
	char line[300];
	
	char username[50], password[50];
	char score[50], clearedRow[50], totalBlock[50];
	
	while(fgets(line, sizeof(line), fp)){
		sscanf(line, "%[^,],%[^,],%[^,],%[^,],%[^\n]\n", username, password, score,
		clearedRow, totalBlock);
		unsigned int scoreIn = (unsigned int)atoi(score);
		unsigned int clearedIn = (unsigned int)atoi(clearedRow);
		unsigned int blockIn = (unsigned int)atoi(totalBlock);
		insert(username, password, scoreIn, clearedIn, blockIn);
	}
	
	fclose(fp);
}

int loadBlock(){
	FILE *fp = fopen("block.txt", "r");
	int count = 0;
	
	char block[6][7];
	for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 6; j++) {
            block[i][j] = '.';
        }
        block[i][6] = '\0';
    }
	
	char line[10] = {0};
	int size = sizeof(line);
	
	int row = 0;
	
	while(fgets(line, size, fp)){
		if(line[0] == '='){
			count++;
			insertDouble(createBlock(block));
			row = 0;
		}
		else{
			strcpy(block[row], line);
			row++; 
		}
	}
	
	fclose(fp);
	
	return count;
}

void exportBlock(){
	FILE *fp = fopen("block.txt", "w");
	
	Block *curr = blockListHead;
	while(curr){
		for(int i = 0; i < 6; i++){
			for(int j = 0; j < 6; j++){
				fprintf(fp, "%c", curr->tiles[i][j]);
			}
		fprintf(fp, "\n");
		}
		fprintf(fp, "=\n");
		curr = curr->next;
	}

	fclose(fp);
}

void exportUser(){
	FILE *fp = fopen("user.txt", "w");
	
	
	for(int i = 0; i < TABLE_SIZE; i++){
		User *curr = tableHead[i];
		while(curr){
			fprintf(fp, "%s,%s,%d,%d,%d\n",
			curr->username, curr->password, curr->score, curr->clearedRow, curr->totalBlock);
			curr = curr->next;
		}	
	}
	

	fclose(fp);
}

void viewBlock(int flag){
	Block *curr = (flag)? blockListHead : blockListTail;
	while( curr ){
		printf("Tiles Amount : %d\n", curr->numTiles);
		for(int i = 0; i < 6; i++){
			for(int j = 0; j < 6; j++){
				printf("%c", curr->tiles[i][j]);
			}
			printf("\n");
		}
		printf("==========INI SEPARATOR===========\n");
		curr = (flag)? curr->next : curr->prev;
	}
}

Block *getRandBlock(int num){
	int count = 0;
	Block *curr = blockListHead;
	while ( curr ){
		if(count == num) return curr;
		count++;
		curr = curr->next;
	}
	
	return NULL;
}

void goToContainerCoordinate(int x, int y){
	printf("\x1b[%d;%dH", 30-y, x+14);
}

const char *getColor(int color){
	switch(color){
		case 0:
			return RESET;
		case 1:
			return YELLOW;
		case 2:
			return GREEN;
		case 3:
			return RED;
		case 4:
			return BLUE;
		case 5:
			return CYAN;
	}
}

void printBlockOnCoordinate(Block *block, int x, int y, int color, int flag) {
    for (unsigned int i = block->bottom; i >= block->top; i--) { 
        for (unsigned int j = block->leftmost; j <= block->rightmost; j++) {
            int newX = x + (j - block->leftmost);
            int newY = y + (i - block->top);
            
			goToContainerCoordinate(newX, newY);
            
			if(block->tiles[block->bottom + block->top - i][j] == '#')		
            printf("%s%c%s", getColor(color), (flag)? '*' : '#', RESET);
        }
        if (i == block->top) break;
    }
}

int isValid(Cell container[][CONTAINER_WIDTH + 1], Block *block, int currX, int currY){
	for (unsigned int i = block->bottom; i >= block->top; i--) { 
        for (unsigned int j = block->leftmost; j <= block->rightmost; j++) {
            int newX = currX + (j - block->leftmost);
            int newY = currY + (i - block->top);
            
            if(newY > CONTAINER_HEIGHT) continue;
            
            newX = newX - 1;
            newY = CONTAINER_HEIGHT - newY;
            
			goToContainerCoordinate(newX, newY);
            
            
			if(block->tiles[block->bottom + block->top - i][j] == '#' && 
			container[newY][newX].block != '.') return 0;
        }
        if (i == block->top) break;
    }
    
    return 1;
}

Block *rotateBlock(Block *block){
	char newTiles[6][7] ={0};

	for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 6; j++) {
            newTiles[j][5 - i] = block->tiles[i][j];
        }
    }
	Block *rotatedBlock = createBlock(newTiles);
    
    return rotatedBlock;
}

int clearLines(Cell container[][CONTAINER_WIDTH + 1]){
	int clearedLines = 0;
	for(int i = 1; i < CONTAINER_HEIGHT; i++){
		int toClear = 1;
		for(int j = 0; j < CONTAINER_WIDTH; j++) if (container[i][j].block == '.'){
			toClear = 0; break;
		}
		
		if(!toClear) continue;
		
		clearedLines++;
		
		for(int j = i; j > 0; j--){
			for(int k = 0; k < CONTAINER_WIDTH; k++){
				container[j][k].block = container[j - 1][k].block;		
				container[j][k].color = container[j - 1][k].color;		
			}
		}
		
		for(int j = 0; j < CONTAINER_WIDTH; j++) container[0][j].block = '.';
	}
	
	return clearedLines;
}

void addBlockToContainer(Block *block, Cell container[][CONTAINER_WIDTH + 1], int currX, int currY, int color){
	for (unsigned int i = block->bottom; i >= block->top; i--) { 
        for (unsigned int j = block->leftmost; j <= block->rightmost; j++) {
            int newX = currX + (j - block->leftmost);
            int newY = currY + (i - block->top);
            
            newX = newX - 1;
            newY = CONTAINER_HEIGHT - newY;
        
			goToContainerCoordinate(newX, newY);
            
			if(block->tiles[block->bottom + block->top - i][j] == '#'){
				container[newY][newX].block	= '#';
				container[newY][newX].color	= color;
			} 
        }
        if (i == block->top) break;
    }
    
}
	
int notGameOver(Cell container[][CONTAINER_WIDTH + 1]){
	for(int j = 0; j < CONTAINER_WIDTH; j++) 
	if (container[0][j].block == '#')
	return 0;
	return 1;
}

void gameover(){
	for(int i = 0; i < 7; i++){
		printf("\x1b[%d;%dH         ", 7, 9*(i));
		for(int j = 0; j < 24; j++){
			printf("\x1b[%d;%dHGAMEOVER ", j + 8, 9*(i)+1);
		}
		Sleep(500);
	}

	system("cls");
	printLogo("Logo.txt");
	
	printf("\x1b[16;17HYou lost...");
	printf("\x1b[17;17HPress enter to continue... ");
	
	getchar();
}

int pausePage(){
	system("cls");
	printLogo("Logo.txt");
	printf("\x1b[16;17HAre you sure want exit [Y]?");
	char a = getch();
	if(a == 'y' || a == 'Y') return 1;
	else return 0;
}

void printSkeleton(){
	system("cls");
	printLogo("Logo.txt");	
	
	char pointsBorder[3][12] = {
		"[=========]",
		"|         |",
		"{=========}"
	};
	
	char nextBlockRow[10][11]{
		"[========]",
		"|  Next  |",
		"+========3",
		"|.      .|",
		"|.      .|",
		"|.      .|",
		"|.      .|",
		"|.      .|",
		"|.      .|",
		"{========}"
	};
	
	char containerBorder[CONTAINER_HEIGHT + 1][CONTAINER_WIDTH + 3] = {
		"|                            |",
		"|                            |",
		"|                            |",
		"|                            |",
		"|                            |",
		"|                            |",
		"|                            |",
		"|                            |",
		"|                            |",
		"|                            |",
		"|                            |",
		"|                            |",
		"|                            |",
		"|                            |",
		"|                            |",
		"|                            |",
		"|                            |",
		"|                            |",
		"L============================7"
	};
	printf("\x1b[8;2HScore");
	for(int i = 0; i < 3; i++){
		printf("\x1b[%d;2H", 9 + i);
		for(int j = 0; j < 12; j++){
			if(pointsBorder[i][j] == '[') printf("%c", 201);
			else if(pointsBorder[i][j] == ']') printf("%c", 187);
			else if(pointsBorder[i][j] == '{') printf("%c", 200);
			else if(pointsBorder[i][j] == '}') printf("%c", 188);
			else if(pointsBorder[i][j] == '|') printf("%c", 186);
			else if(pointsBorder[i][j] == '=') printf("%c", 205);
			else printf("%c", pointsBorder[i][j]);
		}
	}
	
	printf("\x1b[13;2HClear Row");
	for(int i = 0; i < 3; i++){
		printf("\x1b[%d;2H", 14 + i);
		for(int j = 0; j < 12; j++){
			if(pointsBorder[i][j] == '[') printf("%c", 201);
			else if(pointsBorder[i][j] == ']') printf("%c", 187);
			else if(pointsBorder[i][j] == '{') printf("%c", 200);
			else if(pointsBorder[i][j] == '}') printf("%c", 188);
			else if(pointsBorder[i][j] == '|') printf("%c", 186);
			else if(pointsBorder[i][j] == '=') printf("%c", 205);
			else printf("%c", pointsBorder[i][j]);
		}
	}
	
	printf("\x1b[18;2HBlock");
	for(int i = 0; i < 3; i++){
		printf("\x1b[%d;2H", 19 + i);
		for(int j = 0; j < 12; j++){
			if(pointsBorder[i][j] == '[') printf("%c", 201);
			else if(pointsBorder[i][j] == ']') printf("%c", 187);
			else if(pointsBorder[i][j] == '{') printf("%c", 200);
			else if(pointsBorder[i][j] == '}') printf("%c", 188);
			else if(pointsBorder[i][j] == '|') printf("%c", 186);
			else if(pointsBorder[i][j] == '=') printf("%c", 205);
			else printf("%c", pointsBorder[i][j]);
		}
	}
	
	printf("\x1b[23;2HControls:");
	printf("\x1b[24;1H-----------");
	printf("\x1b[25;2H'a' left");
	printf("\x1b[26;2H'd' right");
	printf("\x1b[27;2H's' down");
	printf("\x1b[28;2H'w' rotate");
	printf("\x1b[29;2H' ' hard");
	printf("\x1b[30;2Hdrop");
	
	for(int i = 0; i < CONTAINER_HEIGHT + 1; i++){
		printf("\x1b[%d;14H", (30 - CONTAINER_HEIGHT) + i);
		for(int j = 0; j < CONTAINER_WIDTH + 2; j++){
			if(containerBorder[i][j] == '|') printf("%c", 186);
			else if(containerBorder[i][j] == 'L') printf("%c", 200);
			else if(containerBorder[i][j] == '7') printf("%c", 188);
			else if(containerBorder[i][j] == '=') printf("%c", 205);
			else printf("%c", containerBorder[i][j]);
		}
	}
	
	for(int i = 0; i < 10; i++){
		printf("\x1b[%d;45H", 8 + i);
		for(int j = 0; j < 10; j++){
			if(nextBlockRow[i][j] == '[') printf("%c", 201);
			else if(nextBlockRow[i][j] == ']') printf("%c", 187);
			else if(nextBlockRow[i][j] == '{') printf("%c", 200);
			else if(nextBlockRow[i][j] == '}') printf("%c", 188);
			else if(nextBlockRow[i][j] == '|') printf("%c", 186);
			else if(nextBlockRow[i][j] == '+') printf("%c", 204);
			else if(nextBlockRow[i][j] == '3') printf("%c", 185);
			else if(nextBlockRow[i][j] == '=') printf("%c", 205);
			else printf("%c", nextBlockRow[i][j]);
		}
	}
	
	printf("\x1b[19;46Hnotes:");
	printf("\x1b[20;45H-----------");
	printf("\x1b[21;45H> Press 'p'");
	printf("\x1b[22;45H  to pause");
	printf("\x1b[23;45H  the game");
	printf("\x1b[24;45H> Press 'l'");
	printf("\x1b[25;45H  to move");
	printf("\x1b[26;45H  the next");
	printf("\x1b[27;45H  Block");
}

void exitGame(User *user, int score, int clearedRow, int block){
	system("cls");
	printLogo("Logo.txt");
	
	char statusFrame[7][23]{
		"[====================]",
		"|                    |",
		"+====================3",
		"| Final score :      |",
		"| Cleared row :      |",
		"| Block count :      |",
		"{====================}"
	};
	
	for(int i = 0; i < 7; i++){
		printf("\x1b[%d;8H", 12 + i);
		for(int j = 0; j < 22; j++){
			if(statusFrame[i][j] == '[') printf("%c", 201);
			else if(statusFrame[i][j] == ']') printf("%c", 187);
			else if(statusFrame[i][j] == '{') printf("%c", 200);
			else if(statusFrame[i][j] == '}') printf("%c", 188);
			else if(statusFrame[i][j] == '|') printf("%c", 186);
			else if(statusFrame[i][j] == '+') printf("%c", 204);
			else if(statusFrame[i][j] == '3') printf("%c", 185);
			else if(statusFrame[i][j] == '=') printf("%c", 205);
			else printf("%c", statusFrame[i][j]);
		}
	}
	
	printf("\x1b[15;24H%d", score);
	printf("\x1b[16;24H%d", clearedRow);
	printf("\x1b[17;24H%d", block);
	for(int i = 0; i < 7; i++){
		printf("\x1b[%d;32H", 12 + i);
		for(int j = 0; j < 22; j++){
			if(statusFrame[i][j] == '[') printf("%c", 201);
			else if(statusFrame[i][j] == ']') printf("%c", 187);
			else if(statusFrame[i][j] == '{') printf("%c", 200);
			else if(statusFrame[i][j] == '}') printf("%c", 188);
			else if(statusFrame[i][j] == '|') printf("%c", 186);
			else if(statusFrame[i][j] == '+') printf("%c", 204);
			else if(statusFrame[i][j] == '3') printf("%c", 185);
			else if(statusFrame[i][j] == '=') printf("%c", 205);
			else printf("%c", statusFrame[i][j]);
		}
	}
	
	printf("\x1b[13;10HCurrent Stats");
	printf("\x1b[13;34HPrevious Stats");
	
	printf("\x1b[15;48H%d", user->score);
	printf("\x1b[16;48H%d", user->clearedRow);
	printf("\x1b[17;48H%d", user->totalBlock);
	
	printf("\x1b[20;8H!!Previous data will be lost!!");
	printf("\x1b[21;8HDo you want to save your stats [Y | N]?");
	
	while(1){
		char a = getch();
		if(a == 'Y' || a == 'y'){
			insert(user->username, user->password, score, clearedRow, block);
			free(pop(user));
			return;
		}
		else if(a == 'n' || a == 'N') return;
	}
}

void play(int isAdmin, User *user){
	int size = loadBlock();	
	int score = 0;
	int clearedRow = 0;
	int block = 0;
	
	printSkeleton();
	
	Cell container[CONTAINER_HEIGHT][CONTAINER_WIDTH + 1];
	for(int i = 0; i < CONTAINER_HEIGHT; i++){
		for(int j = 0; j < CONTAINER_WIDTH; j++){
			container[i][j].block = '.';
			container[i][j].color = 0;
		}
	}
	
	for(int i = 0; i < 5; i++){
		nextBlock *tempBlock = createNextBlock(getRandBlock(rand()%size)->tiles);
		insertCircular(createNextBlock(getRandBlock(rand() % size)->tiles));
	}	
		
	char header[5][CONTAINER_WIDTH + 1] = {
		"                            ",
		"                            ",
		"                            ",
		"                            ",
		"                            "
	};
	
	Block *currentBlock = getRandBlock(rand() % size);
	int color = rand() % 5 + 1;
	int currX = CONTAINER_WIDTH/2 - (currentBlock->rightmost - currentBlock->leftmost)/2, currY = CONTAINER_HEIGHT;
	int previewY = currY;
	
	while(isValid(container, currentBlock, currX, previewY-1)){
		previewY--;
	}
	
	nextBlock *curr = nextBlockHead;
	
	clock_t lastTime = clock();
	
	while(notGameOver(container)){
		clock_t now = clock();
        clock_t elapsed = (now - lastTime) * 1000 / CLOCKS_PER_SEC;
    	
		int exit = 0;	
		while(_kbhit()){
			char a = getch();
			switch(a){
				case 'l':
				case 'L':
					curr = curr->next;
					break;
				case 'a':
				case 'A':
					if(currX > 1 &&
					isValid(container, currentBlock, currX - 1, currY)) currX--;
					break;
				case 's':
				case 'S':
					if(currY > 1 &&
					isValid(container, currentBlock, currX, currY - 1)) currY--;
					break;
				case 'd':
				case 'D':
					if(currX + currentBlock->rightmost - currentBlock->leftmost < CONTAINER_WIDTH &&
					isValid(container, currentBlock, currX + 1, currY)) currX++;
					break;
				case ' ':
					currY = previewY;
					break;
				case 'w':
				case 'W':{
					Block *rotatedBlock = rotateBlock(currentBlock);
					if(isValid(container, rotatedBlock, currX, currY)){
						currentBlock = rotatedBlock;
						Block *nextBlockRotated = rotateBlock(createBlock(curr->tiles));
						for(int i = 0; i < 6; i++){
								strcpy(curr->tiles[i], nextBlockRotated->tiles[i]);
						}			
					}
					break;
				}
				case 'p':
				case 'P':
					exit = pausePage();
					printSkeleton();
					break;
			}
			
			if(exit) break;
		}
		
		previewY = currY;
        while(isValid(container, currentBlock, currX, previewY-1)){
			previewY--;
		}
        
		for(int i = 0; i < CONTAINER_HEIGHT; i++){
			printf("\x1b[%d;15H", 30 - CONTAINER_HEIGHT + i);
			for(int j = 0; j < CONTAINER_WIDTH; j++){
				printf("%s%c%s", getColor(container[i][j].color), container[i][j].block, RESET);
			}
			printf("\n");
		}
		
		printBlockOnCoordinate(currentBlock, currX, previewY, color, 1);
		
		for(int i = 0; i < 5; i++){
			printf("\x1b[%d;15H", 25 - CONTAINER_HEIGHT + i);
			for(int j = 0; j < CONTAINER_WIDTH; j++){
				printf(" ", header);
			}
			printf("\n");
		}
		
		for(int i = 0; i < 6; i++){
			printf("\x1b[%d;47H", 11 + i);
			for(int j = 0; j < 6; j++){
				if(curr->tiles[i][j] == '#')
				printf("%s%c%s", getColor(curr->color), curr->tiles[i][j], RESET);
				else printf("%c", curr->tiles[i][j]);
			}
		}
		
		printf("\x1b[10;4H%7d", score);
		printf("\x1b[15;4H%7d", clearedRow);
		printf("\x1b[20;4H%7d", block);
		
		printBlockOnCoordinate(currentBlock, currX, currY, color, 0);
		
		
		if(exit) break;
		
		if(elapsed >= sqrt(15*block) + 1000){
			if(isValid(container, currentBlock, currX, currY-1)){
				currY--;
			}
			else{
				addBlockToContainer(currentBlock, container, currX, currY, color);
				block++;
				
				int cleared = clearLines(container);
				clearedRow += cleared;
				if(cleared) score += (clearedRow)*(180 + 20*clearedRow)/2;
				
				color = curr->color;
				
				nextBlock *temp = curr;
				curr = curr->next;
				currentBlock = createBlock(popCircular(temp)->tiles);
				free(temp);
				insertCircular(createNextBlock(getRandBlock(rand() % size)->tiles));
				
				currX = CONTAINER_WIDTH/2 - (currentBlock->rightmost - currentBlock->leftmost)/2;
				currY = CONTAINER_HEIGHT;
			}
			lastTime = now;
		}
		    

			
	}
		
	gameover();
	
	if(isAdmin) return;
	else exitGame(user, score, clearedRow, block);
	return;
}

void printPage(int numPage){
	int thresh = (numPage-1)*17;
	char line1[58] = "  (-----7-----------------------7-------7-------7-------)";
	char line2[58] = "  | No. | Username              | Score | Clear | Block |";
	char line3[58] = "  [-----+-----------------------+-------+-------+-------]";
	char line4[58] = "  L-----I-----------------------I-------I-------I-------}";
	
	for(int i = 0; i < 58; i++) {
		if(line1[i] == '(') printf("%c", 201);
		else if (line1[i] == ')') printf("%c", 187);
		else if (line1[i] == '-') printf("%c", 205);
		else if (line1[i] == '7') printf("%c", 203);
		else printf("%c", line1[i]);
	}
	printf("\n");
	for(int i = 0; i < 58; i++) {
		if(line2[i] == '|') printf("%c", 186);
		else printf("%c", line2[i]);
	}
	printf("\n");
	for(int i = 0; i < 58; i++) {
		if(line3[i] == '[') printf("%c", 204);
		else if (line3[i] == ']') printf("%c", 185);
		else if (line3[i] == '+') printf("%c", 206);
		else if (line3[i] == '-') printf("%c", 205);
		else printf("%c", line3[i]);
	}
	printf("\n");
	
	int count = 0;
	for(int i = 0; i < TABLE_SIZE; i++){
		User *curr = tableHead[i];
		while(curr){
			count++;
			if(count > thresh && count <= thresh + 17){
				printf("  %c %03d %c %-21s %c %-5u %c %-5u %c %-5u %c\n", 186, count, 186, curr->username, 186, curr->score,
				186, curr->clearedRow, 186, curr->totalBlock, 186);	
			}
			else if(count > thresh + 17 || count > userSize) break;
			curr = curr->next;
		}
		if(count > thresh + 17 || count > userSize) break;
	}
	
	while(count < thresh + 17){
		printf("  %c %03d %c %-21s %c       %c       %c       %c\n", 186, ++count, 186, "", 186,
				186, 186, 186);	
	}
	
	for(int i = 0; i < 58; i++) {
		if(line4[i] == 'L') printf("%c", 200);
		else if (line4[i] == '}') printf("%c", 188);
		else if (line4[i] == 'I') printf("%c", 202);
		else if (line4[i] == '-') printf("%c", 205);
		else printf("%c", line4[i]);
	}
	
}

void view(){
	int pageNum = 1;
	int maxPage = (!(userSize % 17))? userSize/17 : userSize/17 + 1;
	while(1){
		system("cls");
		printLogo("Logo.txt");
		printf("\n\n");
		printPage(pageNum);
		
		printf("\n\nInput 'a' and 'd' to navigate ('q' to exit):"); 
		char a = getch();
		if(a == 'a' || a == 'A'){
			if(pageNum > 1) pageNum--;
		}
		else if(a == 'd' || a == 'D'){
			if(pageNum < maxPage) pageNum++;
		}
		else if(a == 'q' || a == 'Q'){
			return;
		}
	}
}

User *isExistingUser(char* username){
	int index = hash(username);
	
	User *curr = tableHead[index];
	while(curr){
		if(!strcmp(curr->username, username)) return curr;
		curr = curr->next;
	}

	return 0;
}

int checkPassword(char *username, char *password){
	int index = hash(username);
	
	User *curr = tableHead[index];
	
	while(curr){
		if(!strcmp(curr->password, password)) return 1;
		curr = curr->next;
	}
	
	return 0;
}

int enterPassword(char* username, char *password){
	int tries = 0;
	printLogo("Logo.txt");
	while(1){
		printf("\x1b[13;16HPassword: ('0' to back)");
		printf("\x1b[14;16H--------------------------");
		printf("\x1b[16;16H--------------------------");
		
		if(tries) printf("\x1b[18;20H*Incorrect password");
		
		printf("\x1b[15;17H");
		
		int namesize = 0;
		
		while(1) {
			char ch = getch();
			printf("\x1b[15;%dH", 17 + namesize);
			if(namesize == 24) {
				if(ch != '\r'){
					namesize = 0;
					printf("\x1b[15;17H                               ");
					printf("\x1b[15;17H");
					continue;
				}
			}
			
            if (ch == '\r') 
			{	
    			if(namesize == 1 && password[0] == '0') return 1;
				break;
            }
			else if (ch == '\b') 
			{
                if (namesize > 0) {
                    namesize--;
                    printf("\b \b");
                }
            }
            else{
	            putchar('*');
	            password[namesize++] = ch;
			}
    	}
	    password[namesize] = '\0';
        if(checkPassword(username, password)) return 1;
        else {
        	tries++;
        	namesize = 0;
			printf("\x1b[15;17H                               ");
			printf("\x1b[15;17H");
			continue;
		}
		
	}
}

char* createPassword(char *password){
	while(1){
		printLogo("Logo.txt");
		printf("\x1b[13;16HPassword: ('0' to back)");
		printf("\x1b[14;16H--------------------------");
		printf("\x1b[16;16H--------------------------");
		
		printf("\x1b[18;13H[ ] Length 8-24 (inclusive)");
		printf("\x1b[19;13H[ ] contains upper case character");
		printf("\x1b[20;13H[ ] contains lower case character");
		printf("\x1b[21;13H[ ] contains symbol or numeric");
		printf("\x1b[22;17Hcharacter");
		printf("\x1b[15;17H");
		
		int namesize = 0;
		int flagUp = 0;
		int flagLow = 0;
		int flagSymNum = 0;
		char lastChar = '0';
		while(1) {
			if(namesize >= 8 && namesize <= 24) printf("\x1b[18;14Hv");
			else printf("\x1b[18;14H ");
			if(flagUp) printf("\x1b[19;14Hv");
			else printf("\x1b[19;14H ");
			if(flagLow) printf("\x1b[20;14Hv");
			else printf("\x1b[20;14H ");
			if(flagSymNum) printf("\x1b[21;14Hv");
			else printf("\x1b[21;14H "); 
            
			char ch = getch();
			printf("\x1b[15;%dH", 17 + namesize);
			if(namesize == 24) {
				if(ch != '\r'){
					namesize = 0;
					flagUp = 0;
					flagLow = 0;
					flagSymNum = 0;
					printf("\x1b[15;17H                               ");
					printf("\x1b[15;17H");
					continue;
				}
			}
			
            if (ch == '\r') 
			{
				if(flagUp && flagLow && flagSymNum && (namesize >= 8 && namesize <= 24)) break;
                else {
                	if(namesize == 1 && password[0] == '0') return password;
                	else{
                	namesize = 0;
					flagUp = 0;
					flagLow = 0;
					flagSymNum = 0;
					printf("\x1b[15;17H                               ");
					printf("\x1b[15;17H");
					continue;	
					}
				}
            }
			else if (ch == '\b') 
			{
                if (namesize > 0) {
                    namesize--;
                    printf("\b \b");
                    if(password[namesize] >= 'a' && password[namesize] <= 'z') flagLow--;
                    else if(password[namesize] >= 'A' && password[namesize] <= 'Z') flagUp--;
                    else flagSymNum--;
                }
                continue;
            }
            else if (ch >= 'a' && ch <= 'z')
            {
            	flagLow++;
			}
			else if(ch >= 'A' && ch <= 'Z')
			{
				flagUp++;
			}
			else {
				flagSymNum++;
            }
            putchar('*');
            password[namesize++] = ch;
            lastChar = ch;
    	}
    	password[namesize] = '\0';
	    
	    return password;
	}
}

void addBlock(){
	system("cls");
	char border[8][9] = {
		"[------]",
		"|      |",
		"|      |",
		"|      |",
		"|      |",
		"|      |",
		"|      |",
		"(------)",
	};
	
	char block[6][7] = {
		"......",
		"......",
		"......",
		"......",
		"......",
		"......"
	};
	
	int posY = 1, posX = 1;
	int mode = 1;
	int numDrawn = 0;
	printLogo("Logo.txt");
	while(1){
		for(int i = 0; i < 8; i++){
			printf("\x1b[%d;%dH", 11 + i, 4);
			for(int j = 0; j < 8; j++){
				if(border[i][j] == '[') printf("%c", 201);
				else if(border[i][j] == ']') printf("%c", 187);
				else if(border[i][j] == '(') printf("%c", 200);
				else if(border[i][j] == ')') printf("%c", 188);
				else if(border[i][j] == '-') printf("%c", 205);
				else if(border[i][j] == '|') printf("%c", 186);
				else {
					if(i == posY && j == posX)
					{
						if(mode) printf(GREEN"#"RESET);
						else printf(RED"."RESET);
					}
					else printf("%c", border[i][j]);
				}
			}
			printf("\n");
		}
		
		for(int i = 0; i < 6; i++){
			printf("\x1b[%d;%dH", 12 + i, 5);
			for(int j = 0; j < 6; j++){
				if(i == posY && j == posX)
				{
					if(mode) printf(GREEN"#"RESET);
					else printf(RED"."RESET);
				}
				else printf("%c", block[i][j]);
			}
			printf("\n");
		}
		
		printf("\x1b[12;16HDraw your unique Block!");
		printf("\x1b[13;17Hw, a, s, d -> control position");
		printf("\x1b[14;17He          -> change mode (erase/draw)");
		printf("\x1b[15;17Hspace      -> draw '#'");
		printf("\x1b[16;17Hq          -> save and exit");
		
		char a = getch();
		
		switch(a){
			case 'w':
			case 'W':
				if(posY - 1 >= 0) posY--;
				break;
			case 'a':
			case 'A':
				if(posX - 1 >= 0) posX--;
				break;
			case 's':
			case 'S':
				if(posY + 1 < 6) posY++;
				break;
			case 'd':
			case 'D':
				if(posX + 1 < 6) posX++;
				break;
			case 'e':
			case 'E':
				if(mode) mode = 0;
				else mode = 1;
				break;
			case ' ':
				if(mode){
					if(block[posY][posX] != '#') {
						block[posY][posX] = '#';
						if(numDrawn < 36) numDrawn++;	
					};
				}
				else {
					if(block[posY][posX] == '#'){
						block[posY][posX] = '.';
						if(numDrawn > 0) numDrawn--;	
					}	
				}
				break;
			case 'q':
				if(numDrawn){
					insertDouble(createBlock(block));
					return;	
				}
				else{
					printf("\x1b[18;16HPlease draw something...");
				}
				break;
		}
	}
}


void removeBlock(){
	system("cls");
	char border[10][11] = {
		"[--------]",
		"|........|",
		"|.      .|",
		"|.      .|",
		"|.      .|",
		"|.      .|",
		"|.      .|",
		"|.      .|",
		"|........|",
		"(--------)",
	};
	
	char block[6][7] = {
		"......",
		"......",
		"......",
		"......",
		"......",
		"......"
	};
	
	int mode = 1;
	int numDrawn = 0;
	printLogo("Logo.txt");
	Block *curr = blockListHead;
	if(!curr){
		printf("\x1b[16;6HNo block yet...");
		printf("\x1b[17;6HPress enter to continue...");
		char a = getchar();
		return;
	}
	while(1){
		for(int i = 0; i < 10; i++){
			printf("\x1b[%d;%dH", 12 + i, 4);
			for(int j = 0; j < 10; j++) {
				if(border[i][j] == '[') printf("%c", 201);
				else if(border[i][j] == ']') printf("%c", 187);
				else if(border[i][j] == '(') printf("%c", 200);
				else if(border[i][j] == ')') printf("%c", 188);
				else if(border[i][j] == '-') printf("%c", 205);
				else if(border[i][j] == '|') printf("%c", 186);
				else printf("%c", border[i][j]);
			}
			printf("\n");
		}
		
		for(int i = 0; i < 6; i++){
			printf("\x1b[%d;%dH", 14 + i, 6);
			for(int j = 0; j < 6; j++){
				printf("%c", curr->tiles[i][j]);
			}
			printf("\n");
		}
		
		printf("\x1b[13;16HChoose block that you want to delete");
		printf("\x1b[14;16H======================================");
		printf("\x1b[15;16H  a, d -> change block");
		printf("\x1b[16;16H  e    -> remove block");
		printf("\x1b[17;16H  s    -> sort block list '#'");
		printf("\x1b[18;16H  q    -> exit");
		
		char a = getch();
		char confirm;
		
		switch(a) {
			case 'd':
			case 'D':
				if(mode){
					if(curr->next) curr = curr->next;
				}
				else{
					if(curr->prev) curr = curr->prev;
				}
				break;
			case 'a':
			case 'A':
				if(mode){
					if(curr->prev) curr = curr->prev;
				}
				else{
					if(curr->next) curr = curr->next;
				}
				break;
			case 'e':
			case 'E':
				printf("\x1b[19;16HAre you sure you want to delete");
				printf("\x1b[20;16Hthis block [Y]?");
				confirm = getch();
				if(confirm == 'y' || confirm == 'Y'){
					Block *temp = popDouble(curr);
					if(mode){
						curr = blockListHead;
					}
					else curr = blockListTail;
					free(temp);
					printf("\x1b[19;16HBlock remove successfully               ");
					printf("\x1b[20;16H                                        ");
				}
				else{
					printf("\x1b[19;16H                                        ");
					printf("\x1b[20;16H                                        ");
				}
				break;
			case 's':
			case 'S':
				if(mode) {
					mode = 0;
					curr = blockListTail;	
				}
				else {
					mode = 1;;
					curr = blockListHead;	
				}
				break;
			case 'q':
				return;
		}
	}
}

void adminMenu(){
	loadBlock();
	while(1){
		int opt;
		while(1){
			system("cls");
			opt = -1;
			printLogo("Logo.txt");
			printf("\n\n\n\n");
			printf("1. Play Game\n");
			printf("2. Add new Block\n");
			printf("3. Remove Block\n");
			printf("4. Log out and save\n");
			printf(">> "); scanf("%d", &opt); getchar();
			if(opt >= 1 && opt <= 4) break;
		}
		
		switch(opt){
			case 1:
				buffer();
				play(1, 0);
				clearNextBlockList();
				break;
			case 2:
				addBlock();
				break;
			case 3:
				removeBlock();
				break;
			case 4:
				exportBlock();
				clearBlockList();
				return;
		}
	}
}

User* loginPage(){
	while(1){
		system("cls");
		char username[21] = "";
		printLogo("Logo.txt");
		while(1){
			username[0] = '\0';
			printf("\x1b[14;16HUsername: ('0' to back)");
			printf("\x1b[15;16H--------------------------");
			printf("\x1b[17;16H--------------------------");
			printf("\x1b[16;17H");
			scanf("%[^\n]", username); getchar();
			
			int len = strlen(username);
			
			printf("\x1b[16;16H                                                       ");
			printf("\x1b[18;0H                                                       ");
			printf("\x1b[19;0H                                                       ");
			printf("\x1b[20;0H                                                       ");
			printf("\x1b[21;0H                                                       ");
			
			int valid = 0;
			if(username[0] == '\0') printf("\x1b[19;16H*username must not be empty");
			else if(len < 4 || len > 20) printf("\x1b[19;12H*username must between 4-20 (inclusive)");
			else {
				int flag = 0;	
				for(int i = 0; username[i] != '\0'; i++) 
				if(!isalnum(username[i]) && username[i] != '.'
				&& username[i] != '-' && username[i] != '_'){
					flag = 1;
					break;
				}
				
				if(flag) {
					printf("\x1b[19;12H*username must only alphanumeric, '.',");
					printf("\x1b[20;12H'-', and '_' character");
				}
				else valid = 1;
			}
			
			if(!strcmp(username, "0")) return 0;
			if(valid) break;
		}
		
		char password[25];
		if(strcmp(username, "Admin") == 0) {
			adminMenu();
			return 0;	
		}
		else{
			User *user = NULL;
			if(user = isExistingUser(username)){
				system("cls");
				printLogo("Logo.txt");
				printf("\x1b[16;12HUser already registered! Want to login [Y]?");
				char a = getch();
				if(a == 'y' || a == 'Y') {
					system("cls");
					if(enterPassword(username, password)){
						if(!strcmp(password, "0")) return 0;
						else return user;	
					} 
				}
				else return 0;
			}
			else{
				system("cls");
				printLogo("Logo.txt");
				printf("\x1b[16;12HRegister new user! Want to register [Y]?");
				char a = getch();
				if(a == 'y' || a == 'Y') {
					system("cls");
					strcpy(password, createPassword(password));
					if(!strcmp(password, "0")) return 0;
				}
				else return 0;
								
				insert(username, password, 0, 0, 0);
				
				user = isExistingUser(username);
				
				return user;
			}
		}
		
	}
}

void printExit(){
	system("cls");
	char art[34][79] = {
	"                                     ******#                                  ",
	"                            ****                   ,****                      ", 
	"                      **%   //*(((#####%%%(####((((//    **(                  ",
	"                  **/  //((#%%&%&&&&&&%&&&&&&&#&&&&&%(#(//   **               ",
	"               %*   /(#(%&&&&&&&&&&&&&,,,...&&&&&&&&&&&#&(#///  **            ",
	"             **  /(#%&&&&&&&&&&&&&&,,,,,,,,,...&&&&&#&&&&&&&%((/  **          ",
	"           **  /(#&&&&&&&&&&&&&&&,,,,,,,,,,,,,,..&&&&#&&&&&&&&&#(// **        ",
	"          *  /(#&&&%#&&&&&&&&&,,,,,,,,,,,,,,,,(((&&&&&&&&&&%%#&&&#(/  **      ",
	"        ** *(#%%&&&&&&&&&&#&,,,,,,,#,,,,,,,(((&&&&&&&&&&&&&&&&&&&&%#(/ %*     ",
	"       ** /(#&&&&&&&&&&&&,,,,,,,,,,,,,,,,(((&&&&&&&&&&&&&&&&&&&&&&&&#(/  *    ",
	"      (* /(#&%#&&&&&&&&,,,,,,,,,,,,,,%(((&&&&&,,,...&&&&&&&&&%&&&&##&#(/ %*   ",
	"      *  (#&&%&&&&&&,,,,,,,,%,,,,,,(((&&&&&&,,,,,,,(..%&&&&&&&&&&&&&&&#(/ *#  ",
	"     ** /(%&&&&&&&,,,,,,,,,,,,,,%((&&&&&&,,,,,,,,,,,,,...&&&&&&&&&&&&&%(/  *  ",
	"     ** /#%&&&&&&&&,,,,,,,,,,,,,,,(((&&&&&,,,,,,,,,,,%,,(..%&&#&&&&&%&&#(  *  ",
	"     *  (#&&&&&&&&&&&%,,,,,(,,,,,,,,(((&&&&&,,,,,,,,,,,,,,,...#&&&&&&&&#(/ *  ",
	"     ** /#%&&&&&&&&&&&&&%,,,,,,,,,,,,,,,,,(((&&&&,%,,,,,,,,,,,,(..%&&&%&&#(  *",
	"     ** /(%&&&&&&&&&&&&&&&%,,,,,,,,,,((((&&&&&,,,%,,,,,,,,,,,(((&&&&&&%(/  *  ",
	"      *  (#&&%&&&&&&&&&&&&&&&,,,,,%((%&&&&&%,,,,,,,,,,,,,,(((&&&&&&&&&#(/ *   ",
	"      /* /(#&##&&&&&&&&&&&&&&&&%(((&&&&&&,,,,,,,,,,,,,%,(((&&%&&&&%#&%(/ **   ",
	"       ** /(#&&&&&&&&&&&&&&&&&&&&&&&&%,,,,%,,,,,,,,,,(((&&&&&&&&&&&&%(/  *    ",
	"        ** .(#&&&&&&&&&&&&#&&&&&&&&,,,,,,,,,,,,,,,,(((&&&&&&&&&&&&&#(/ **     ",
	"          *  /(%&&&%#&&&&&&&&&&&%,,,,,,,,,,,,,,%(((&&&&&&&&&%#&&%%(/  **      ",
	"           **  ((%&&&&&&&&&&&&&&&&,,,,,,,,,,,,(((&&&&%&&&&&&&&&%#(/ **        ",
	"             **  /(#%&&&&&&&&&&&&&&&&,,,,,,(((&&&&&&#&&&&&&&%((/  **          ",
	"                *#/(#(&&&&&&&&&&&&&&&,((((&&&&&&&&&&&%&(#/(/  **              ",
	"                  ***  /*(#%%&&#&&&&&&%&&&&&&&%&&&&&%(#((/   **               ",
	"                      ***   ///((###%%%%%%(%%###((((/    **                   ",
	"                           ****                   %***                        ",
	"                                     #******                                  ",
	"                                                                              ",
	"            ===========================================================       ",
	"            |      Confront the challenges of learning and outgrow    |       ",
	"            |              the boundaries together ~ 24-2             |       ",
	"            ===========================================================       "
	};
	
	for(int i = 0; i < 34; i++){
		for(int j = 0; j < 78; j++){
			if(art[i][j] == ',') printf("\x1b[%d;%dH%s,%s", i + 1, j + 1,
			CYAN, RESET);
		}
	}
	
	Sleep(100);
	
	for(int j = 5; j < 42; j++){
		for(int i = 0; i < 30; i++){
			if(art[i][j] != ',') {
				if(art[i][j] == '&') printf(BLUE);
				printf("\x1b[%d;%dH%c", i + 1, j + 1, art[i][j]);
				printf(RESET);	
			}
			if(art[i][83-j] != ',') {
				if(art[i][83-j] == '&') printf(BLUE);
				printf("\x1b[%d;%dH%c", i + 1, 83 - j, art[i][83-j]);	
				printf(RESET);
			}
		}
		Sleep(100);
	}
	
	printf("\x1b[29;79H\n\n");
	for(int i = 30; i < 34; i++){
		printf("%s\n", art[i]);
	}
}

void exitPage(){
	printExit();
	exportUser();
	clearUserTable();
	exit(0);
}

void mainMenu(){
	while(1){
		int opt;
		while(1){
			system("cls");
			opt = -1;
			printLogo("Logo.txt");
			printf("\n\n\n\n");
			printf("1. Play\n");
			printf("2. View User\n");
			printf("3. Exit\n");
			printf(">> "); scanf("%d", &opt); getchar();
			if(opt >= 1 && opt <= 3) break;
			else{
				printf("Invalid input!! Input 1-3 (inclusive)\n");
				printf("Press enter to continue... "); getchar();
			}
		}
		
		switch(opt){
			case 1:{
				User *user = NULL;
				if(user = loginPage()) {
					buffer();
					play(0, user);	
				}
				clearBlockList();
				clearNextBlockList();
				break;
			}
			case 2:
				buffer();
				view();
				break;
			case 3:
				exitPage();
				break;
		}
	}
}

int main () {
	enableANSIEscapeCode();
	hidecursor();
	srand(time(NULL) * getpid());
	loadUser();
	mainMenu();
	return 0;
}
