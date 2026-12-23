// Name: Zoeya Shahid 
// Student ID: 260201036
// Section: CS-07A

// ============================================================
//  game.cpp  –  Rush Hour Game
//  Department of Computing
//
//  HOW TO BUILD AND RUN:
//    1. bash install-libraries.sh   (only needed once)
//    2. make
//    3. ./game
//
//  This is the main file you will edit to build your game.
//  Read the comments carefully – every section is explained.
// ============================================================

#include "util.h"    // drawing helpers (DrawCircle, DrawSquare, etc.)
#include <iostream>  // for cout / cin
#include <string>    // for string
#include <cmath>     // for cos, sin, sqrt, etc.
#include <fstream>   // for files
#include <ctime>     // for time

using namespace std;


// ============================================================
//  GLOBAL VARIABLES
//  Variables declared here are accessible from every function.
//  Think of them as the "memory" of your game.
// ============================================================

// Position of the player's car (x = horizontal, y = vertical).
// (0, 0) is the bottom-left corner of the window.
int carX = 400;
int carY = 400;

// The player's score (increases as the game progresses).
int score = 0;
// Which screen are we on?
// 0 = main menu, 1 = leaderboard screen, 2 = game screen, 3 = taxi color screen
int gameState = 0;

// Which taxi did the player get? 1 = yellow, 2 = red, 0 = not chosen yet
int taxiColor = 0;
// The board is 400 boxes (20 rows x 20 columns) made with "new"
// 0 = road, 1 = building
int** board = NULL;

// Where the taxi is. Row 0 = top, column 0 = left
int taxiRow = 0;
int taxiCol = 0;
// Passengers: passRow[i] and passCol[i] are the box of passenger i
int passCount = 3;
int* passRow = NULL;
int* passCol = NULL;
bool hasPassenger = false;   // is someone in the taxi?
int destRow = -1;            // -1 = no destination
int destCol = -1;
bool justHit = false;   // stops the same crash counting twice
float myBrown[3] = {0.6, 0.4, 0.2};
// Cars: 0 = up, 1 = down, 2 = left, 3 = right
int carCount = 0;
int* carRow = NULL;
int* carCol = NULL;
int* carDir = NULL;
int carWait = 12;     // timer ticks between car moves (smaller = faster)
int carTick = 0;
int taxiWait = 0;    // ticks before the taxi can move again
int drops = 0;       // successful drop-offs
int lastOvertaken = -1;   // the last car that gave us +1
float myPurple[3] = {0.6, 0.2, 0.8};
string topNames[5];
int topScores[5];
int startTime = 0;
int timeLeft = 180;   // 3 minutes
bool autoMode = false;   // is the taxi driving itself?
int steps[20][20];       // how many moves each box is from the target
string playerName = "";   // screen 4 = typing the name
// Our own yellow (red, green, blue). His YELLOW is really yellow-green
float myYellow[3] = {1.0, 0.85, 0.0};

// Controls which direction the demo car is moving.
// true  -> moving left
// false -> moving right
bool movingLeft = true;


// ============================================================
//  SetCanvasSize
//
//  Sets up the coordinate system for the game window.
//  After this call, positions go from (0,0) at the
//  bottom-left to (width-1, height-1) at the top-right.
//
//  You do NOT need to change this function.
// ============================================================
void SetCanvasSize(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);  // map pixels to screen coordinates
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}


// ============================================================
//  drawCar
//
//  Draws the player's car as a white square at (carX, carY).
//  To change the car's appearance, modify what's inside here.
// ============================================================
void drawCar() {
    if (taxiColor == 1) {
        DrawSquare(carX, carY, 20, myYellow);
    } else {
        DrawSquare(carX, carY, 20, colors[RED]);
    }
}


// ============================================================
//  moveDemoCar
//
//  Automatically bounces the car left and right across the
//  screen to demonstrate the Timer function.
//  This is just an example – you can replace it with your
//  own movement logic.
// ============================================================
void moveDemoCar() {
    if (movingLeft) {
        carX -= 10;             // move left by 10 pixels
        if (carX < 100) {
            movingLeft = false; // reverse direction at the left edge
        }
    } else {
        carX += 10;             // move right by 10 pixels
        if (carX > 900) {
            movingLeft = true;  // reverse direction at the right edge
        }
    }
}


// ============================================================
//  GameDisplay
//
//  This function is called automatically every frame to draw
//  everything on screen.
//
//  ORDER MATTERS: things drawn later appear on top of things
//  drawn earlier (like layers of paper).
//
//  To add new objects, call drawing functions from util.h here.
// ============================================================
void LoadScores() {
    for (int i = 0; i < 5; i++) {
        topNames[i] = "-";
        topScores[i] = -1000;      // -1000 = empty place
    }
    ifstream file("highscores.txt");
    if (!file) {
        return;                    // first run, no file yet
    }
    for (int i = 0; i < 5; i++) {
        file >> topNames[i] >> topScores[i];
    }
    file.close();
}

void SaveScore() {
    LoadScores();
    if (score > topScores[4]) {    // better than the lowest
        topNames[4] = playerName;
        topScores[4] = score;
        // move the new score up to its place
        for (int i = 4; i > 0; i--) {
            if (topScores[i] > topScores[i - 1]) {
                swap(topScores[i], topScores[i - 1]);
                swap(topNames[i], topNames[i - 1]);
            }
        }
    }
    ofstream file("highscores.txt");
    if (!file) {
        cout << "Could not save scores" << endl;
        return;
    }
    for (int i = 0; i < 5; i++) {
        file << topNames[i] << " " << topScores[i] << endl;
    }
    file.close();
}

void DrawEndScreen() {
    DrawString(400, 600, "TIME UP", colors[WHITE]);
    DrawString(400, 500, "Final Score: " + Num2Str(score), colors[WHITE]);
    if (score >= 100) {
        DrawString(400, 450, "YOU WIN!", colors[GREEN]);
    } else {
        DrawString(400, 450, "YOU LOSE", colors[RED]);
    }
    DrawString(400, 400, "Press Esc to Quit", colors[WHITE]);
}

// Draws the main menu screen
void DrawMenu() {
    DrawString(400, 600, "RUSH HOUR", colors[WHITE]);
    DrawString(400, 500, "Press 1 to Play", colors[GREEN]);
    DrawString(400, 450, "Press 2 for Leaderboard", colors[GREEN]);
    DrawString(400, 400, "Press Esc to Quit", colors[RED]);
}

// Draws the leaderboard screen (empty for now)
void DrawLeaderboard() {
    DrawString(400, 600, "LEADERBOARD", colors[WHITE]);
    if (topScores[0] == -1000) {
        DrawString(400, 500, "No scores yet", colors[MISTY_ROSE]);
    }
    for (int i = 0; i < 5; i++) {
        if (topScores[i] != -1000) {
            DrawString(400, 500 - i * 40, topNames[i] + "  " + Num2Str(topScores[i]), colors[WHITE]);
        }
    }
    DrawString(400, 250, "Press M for Menu", colors[GREEN]);
}

// Draws the taxi color choice screen
void DrawColorScreen() {
    DrawString(400, 600, "CHOOSE YOUR TAXI", colors[WHITE]);
    DrawString(400, 500, "Press Y for Yellow taxi", myYellow);
    DrawString(400, 450, "Press R for Red taxi", colors[RED]);
    DrawString(400, 400, "Press X for Random taxi", colors[GREEN]);
}
// Turns one box into a building
void MakeBuilding(int row, int col) {
    board[row][col] = 1;
}

// Makes the board. First everything is road, then we add buildings
void CreateBoard() {
    board = new int*[20];              // 20 rows
    for (int row = 0; row < 20; row++) {
        board[row] = new int[20];      // each row gets 20 boxes
        for (int col = 0; col < 20; col++) {
            board[row][col] = 0;
        }
    }

// Random buildings, only in rows 1, 3, 5 ... 19
    for (int row = 1; row < 20; row += 2) {
        int made = 0;
        while (made < 14) {
            int col = GetRandInRange(1, 19);   // gives 1 to 18
            if (board[row][col] == 0) {
                MakeBuilding(row, col);
                made++;
            }
        }
    }   
}

// Gives the memory back
void DeleteBoard() {
    if (board != NULL) {
        for (int row = 0; row < 20; row++) {
            delete[] board[row];       // delete each row first
        }
        delete[] board;                // then the list of rows
        board = NULL;
    }
}

// Puts 5 trees (2) and 5 boxes (3) on random road boxes
void PlaceObstacles() {
    int placed = 0;
    while (placed < 10) {
        int row = GetRandInRange(0, 20);
        int col = GetRandInRange(0, 20);
            // only in the gaps of building rows, so no path gets blocked
            if (board[row][col] == 0 && row % 2 == 1 && col > 0 && col < 19) {
            if (placed < 5) {
                board[row][col] = 2;   // tree
            } else {
                board[row][col] = 3;   // box
            }
            placed++;
        }
    }
}

// Draws all 400 boxes
void DrawBoard() {
    for (int row = 0; row < 20; row++) {
        for (int col = 0; col < 20; col++) {
            int x = col * 40;
            int y = (19 - row) * 40 + 20;   // flipped, because the screen counts from the bottom
            if (board[row][col] == 1) {
                DrawSquare(x, y, 40, colors[BLACK]);
            } else {
                DrawSquare(x, y, 40, colors[WHITE]);
            }
            if (board[row][col] == 2) {      // tree: trunk and leaves
                DrawSquare(x + 16, y + 4, 8, myBrown);
                DrawCircle(x + 20, y + 24, 13, colors[DARK_OLIVE_GREEN]);
            }
            if (board[row][col] == 3) {      // box
                DrawSquare(x + 8, y + 8, 24, myBrown);
            }
        }
    }
}

// Draws the taxi
void DrawTaxi() {
    int x = taxiCol * 40 + 5;
    int y = (19 - taxiRow) * 40 + 25;
    if (taxiColor == 1) {
        DrawSquare(x, y, 30, myYellow);
    } else {
        DrawSquare(x, y, 30, colors[RED]);
    }
}
// Is there already a passenger in this box?
bool IsPassengerAt(int row, int col) {
    for (int i = 0; i < passCount; i++) {
        if (passRow[i] == row && passCol[i] == col) {
            return true;
        }
    }
    return false;
}

bool IsCarAt(int row, int col) {
    for (int i = 0; i < carCount; i++) {
        if (carRow[i] == row && carCol[i] == col) {
            return true;
        }
    }
    return false;
}

// Is this an empty road box?
bool IsFree(int row, int col) {
    if (row < 0 || row > 19 || col < 0 || col > 19) {
        return false;
    }
    if (row == taxiRow && col == taxiCol) {
        return false;
    }
    return board[row][col] == 0 && !IsPassengerAt(row, col) && !IsCarAt(row, col);
}

// Copies one array into another using pointers
void CopyArray(int* from, int* to, int size) {
    for (int i = 0; i < size; i++) {
        to[i] = from[i];
    }
}

// Makes the arrays one bigger and puts a new car at the end
void AddCar() {
    int* biggerRow = new int[carCount + 1];
    int* biggerCol = new int[carCount + 1];
    int* biggerDir = new int[carCount + 1];
    CopyArray(carRow, biggerRow, carCount);
    CopyArray(carCol, biggerCol, carCount);
    CopyArray(carDir, biggerDir, carCount);

    int row;
    int col;
    do {
        row = GetRandInRange(0, 20);
        col = GetRandInRange(0, 20);
    } while (!IsFree(row, col) || abs(row - taxiRow) + abs(col - taxiCol) < 4);

    biggerRow[carCount] = row;
    biggerCol[carCount] = col;
    biggerDir[carCount] = GetRandInRange(0, 4);

    delete[] carRow;
    delete[] carCol;
    delete[] carDir;
    carRow = biggerRow;
    carCol = biggerCol;
    carDir = biggerDir;
    carCount++;
}

void DeleteCars() {
    delete[] carRow;
    delete[] carCol;
    delete[] carDir;
}

void MoveCars() {
    for (int i = 0; i < carCount; i++) {
        if (GetRandInRange(0, 5) == 0) {       // sometimes turn
            carDir[i] = GetRandInRange(0, 4);
        }
        for (int tries = 0; tries < 10; tries++) {
            int row = carRow[i];
            int col = carCol[i];
            if (carDir[i] == 0) row--;
            if (carDir[i] == 1) row++;
            if (carDir[i] == 2) col--;
            if (carDir[i] == 3) col++;
            if (IsFree(row, col)) {
                carRow[i] = row;
                carCol[i] = col;
                break;
            }
            carDir[i] = GetRandInRange(0, 4);  // blocked, try another way
        }
    }
}

// +1 if we drive past a car that was beside us, going the same way
void CheckOvertake(int dir) {
    for (int i = 0; i < carCount; i++) {
        bool beside;
        if (dir < 2) {
            beside = carRow[i] == taxiRow && abs(carCol[i] - taxiCol) == 1;
        } else {
            beside = carCol[i] == taxiCol && abs(carRow[i] - taxiRow) == 1;
        }
        if (beside && carDir[i] == dir && i != lastOvertaken) {
            score += 1;
            lastOvertaken = i;
        }

        
    }
}

void DrawCars() {
    for (int i = 0; i < carCount; i++) {
        int x = carCol[i] * 40;
        int y = (19 - carRow[i]) * 40 + 20;
        DrawSquare(x + 7, y + 7, 26, myPurple);
    }
}

// Puts passenger i on a random empty road box
void PlacePassenger(int i) {
    int row;
    int col;
    do {
        row = GetRandInRange(0, 20);   // gives 0 to 19
        col = GetRandInRange(0, 20);
    } while (board[row][col] != 0 || IsPassengerAt(row, col) || IsCarAt(row, col) || (row == taxiRow && col == taxiCol));
    passRow[i] = row;
    passCol[i] = col;
}

void CreatePassengers() {
    passRow = new int[passCount];
    passCol = new int[passCount];
    for (int i = 0; i < passCount; i++) {
        passRow[i] = -1;   // -1 = not placed yet
        passCol[i] = -1;
    }
    for (int i = 0; i < passCount; i++) {
        PlacePassenger(i);
    }
}

void DeletePassengers() {
    delete[] passRow;
    delete[] passCol;
}

void DrawPassengers() {
    for (int i = 0; i < passCount; i++) {
        int x = passCol[i] * 40 + 20;          // middle of the box
        int y = (19 - passRow[i]) * 40 + 40;
        DrawCircle(x, y, 12, colors[BLUE]);
    }
}
// Is this box directly up, down, left or right of the taxi?
bool IsNextToTaxi(int row, int col) {
    return abs(row - taxiRow) + abs(col - taxiCol) == 1;
}

// Random road box that is not the pickup box, the taxi or a passenger
void MakeDestination(int pickRow, int pickCol) {
    do {
        destRow = GetRandInRange(0, 20);
        destCol = GetRandInRange(0, 20);
    } while ( board[destRow][destCol] != 0|| IsPassengerAt(destRow, destCol)
             || (destRow == pickRow && destCol == pickCol)
             || (destRow == taxiRow && destCol == taxiCol));
}

void PickUp() {
    for (int i = 0; i < passCount; i++) {
        if (IsNextToTaxi(passRow[i], passCol[i])) {
            int oldRow = passRow[i];
            int oldCol = passCol[i];
            PlacePassenger(i);              // a new person appears elsewhere
            MakeDestination(oldRow, oldCol);
            hasPassenger = true;
            return;                         // only one passenger at a time
        }
    }
}

void DropOff() {
    if (taxiRow == destRow && taxiCol == destCol) {
        score += 10;
        hasPassenger = false;
        destRow = -1;
        destCol = -1;
        drops++;
        if (drops % 2 == 0) {      // every 2 drop-offs
            AddCar();
            if (carWait > 2) {
                carWait -= 2;
            }
        }
    }
}

void DrawDestination() {
    if (hasPassenger) {
        DrawSquare(destCol * 40, (19 - destRow) * 40 + 20, 40, colors[GREEN]);
    }
}

void DrawScore() {
    DrawString(830, 780, "Score = " + Num2Str(score), colors[WHITE]);
    DrawString(830, 740, "Name: " + playerName, colors[WHITE]);
    DrawString(830, 700, "Time: " + Num2Str(timeLeft), colors[WHITE]);
    if (autoMode) {
        DrawString(830, 660, "AUTO ON", colors[GREEN]);
    }
}
// Screen where the player types a name
void DrawNameScreen() {
    DrawString(400, 600, "ENTER YOUR NAME", colors[WHITE]);
    DrawString(400, 500, playerName + "_", colors[GREEN]);
    DrawString(400, 400, "Press Enter to start", colors[WHITE]);
}
void GameDisplay() {

    // --- Set background color (Red, Green, Blue, Alpha) ---
    // All values are between 0.0 (dark) and 1.0 (bright).
    // Currently set to solid black.
    glClearColor(0.0, 0.0, 0.0, 1.0);
    glClear(GL_COLOR_BUFFER_BIT);   // apply the background color
    // Show the menu or leaderboard instead of the game
    if (gameState == 0) {
        DrawMenu();
        glutSwapBuffers();
        return;   // stop here, don't draw the demo stuff
    }
    if (gameState == 1) {
        DrawLeaderboard();
        glutSwapBuffers();
        return;
    }
    if (gameState == 3) {
        DrawColorScreen();
        glutSwapBuffers();
        return;
    }
    if (gameState == 4) {
        DrawNameScreen();
        glutSwapBuffers();
        return;
    }
    if (gameState == 5) {       // NEW block
        DrawEndScreen();
        glutSwapBuffers();
        return;
    }
    if (gameState == 2) {
        DrawBoard();
        DrawDestination();
        DrawPassengers();
        DrawCars();
        DrawTaxi();
        DrawScore();
        glutSwapBuffers();
        return;
    }
    // --- Draw game objects ---

    // A red square near the bottom center (x=400, y=20, size=40)
    DrawSquare(400, 20, 40, colors[RED]);

    // A green square in the middle area
    DrawSquare(250, 250, 20, colors[GREEN]);

    // Display the player's score in the top-left area
    DrawString(50, 800, "Score = " + Num2Str(score), colors[MISTY_ROSE]);

    // A triangle: three corner points, then a color
    DrawTriangle(300, 450,   // vertex 1 (x1, y1)
                 340, 450,   // vertex 2 (x2, y2)
                 320, 490,   // vertex 3 (x3, y3)
                 colors[MISTY_ROSE]);

    // A vertical line from (550, 50) to (550, 480) with thickness 10
    DrawLine(550, 50, 550, 480, 10, colors[MISTY_ROSE]);

    // Three red circles in a row (like traffic lights or lives)
    DrawCircle(50, 670, 10, colors[RED]);
    DrawCircle(70, 670, 10, colors[RED]);
    DrawCircle(90, 670, 10, colors[RED]);

    // Some rounded rectangles – (x, y, width, height, color, corner_radius)
    DrawRoundRect(500, 200,  50, 100, colors[DARK_SEA_GREEN],   70);
    DrawRoundRect(100, 200, 100,  50, colors[DARK_OLIVE_GREEN],  20);
    DrawRoundRect(100, 100,  50, 100, colors[DARK_OLIVE_GREEN],  30);
    DrawRoundRect(200, 100, 100,  50, colors[LIME_GREEN],        40);
    DrawRoundRect(350, 100, 100,  50, colors[LIME_GREEN],        20);

    // Draw the player's car
    drawCar();

    // Show everything on screen (do not remove this line)
    glutSwapBuffers();
}


// ============================================================
//  NonPrintableKeys
//
//  Called automatically when an arrow key (or similar
//  non-letter key) is pressed.
//
//  key  -> which key was pressed (e.g. GLUT_KEY_LEFT)
//  x, y -> mouse position when the key was pressed (pixels)
// ============================================================
// Writes a number in a box, only if it is empty road with no number yet
void SetStep(int row, int col, int value) {
    if (row < 0 || row > 19 || col < 0 || col > 19) {
        return;
    }
    if (board[row][col] == 0 && !IsPassengerAt(row, col) && !IsCarAt(row, col)
        && steps[row][col] == 400) {
        steps[row][col] = value;
    }
}

// Numbers every box by how far it is from the target
void FillSteps() {
    for (int row = 0; row < 20; row++) {
        for (int col = 0; col < 20; col++) {
            steps[row][col] = 400;          // 400 = no number yet
        }
    }

    // The target gets 0
    if (hasPassenger) {
        steps[destRow][destCol] = 0;        // go to the green box
    } else {
        for (int i = 0; i < passCount; i++) {
            steps[passRow[i]][passCol[i]] = 0;   // go to any passenger
        }
    }

    // Boxes next to 0 get 1, boxes next to 1 get 2, and so on
    for (int n = 0; n < 399; n++) {
        for (int row = 0; row < 20; row++) {
            for (int col = 0; col < 20; col++) {
                if (steps[row][col] == n) {
                    SetStep(row - 1, col, n + 1);
                    SetStep(row + 1, col, n + 1);
                    SetStep(row, col - 1, n + 1);
                    SetStep(row, col + 1, n + 1);
                }
            }
        }
    }
}
// Moves the taxi to a new box, and takes points if it hits something
void MoveTaxi(int newRow, int newCol) {
    // Don't leave the board
    if (newRow < 0 || newRow > 19 || newCol < 0 || newCol > 19) {
        return;
    }
    // Buildings just stop the taxi
    if (board[newRow][newCol] == 1) {
        return;
    }
    // Hitting a car: yellow -2, red -3
    if (IsCarAt(newRow, newCol)) {
        if (justHit == false) {
            if (taxiColor == 1) {
                score -= 2;
            } else {
                score -= 3;
            }
        }
        justHit = true;
        return;
    }
    // Hitting a person: -5
    if (IsPassengerAt(newRow, newCol)) {
        if (justHit == false) {
            score -= 5;
        }
        justHit = true;
        return;
    }
    // Hitting a tree or box: yellow -4, red -2
    if (board[newRow][newCol] != 0) {
        if (justHit == false) {
            if (taxiColor == 1) {
                score -= 4;
            } else {
                score -= 2;
            }
        }
        justHit = true;
        return;
    }
        int dir = 0;                      // up
    if (newRow > taxiRow) dir = 1;    // down
    if (newCol < taxiCol) dir = 2;    // left
    if (newCol > taxiCol) dir = 3;    // right
    CheckOvertake(dir);
    taxiRow = newRow;
    taxiCol = newCol;
    justHit = false;
}

// The taxi makes one move by itself
void AutoMove() {
    // Same as pressing Space: drop off or pick up, if it can
        if (hasPassenger) {
        DropOff();
    }
    if (hasPassenger == false) {
        PickUp();
    }

    FillSteps();
    int here = steps[taxiRow][taxiCol];

    // Move to a neighbour box that has a smaller number
    if (taxiRow > 0 && steps[taxiRow - 1][taxiCol] < here && !IsCarAt(taxiRow - 1, taxiCol)) {
        MoveTaxi(taxiRow - 1, taxiCol);
    } else if (taxiRow < 19 && steps[taxiRow + 1][taxiCol] < here && !IsCarAt(taxiRow + 1, taxiCol)) {
        MoveTaxi(taxiRow + 1, taxiCol);
    } else if (taxiCol > 0 && steps[taxiRow][taxiCol - 1] < here && !IsCarAt(taxiRow, taxiCol - 1)) {
        MoveTaxi(taxiRow, taxiCol - 1);
    } else if (taxiCol < 19 && steps[taxiRow][taxiCol + 1] < here && !IsCarAt(taxiRow, taxiCol + 1)) {
        MoveTaxi(taxiRow, taxiCol + 1);
    }
}

void NonPrintableKeys(int key, int x, int y) {
    // Arrows work on the game screen, when the taxi is ready
    if (gameState == 2 && taxiWait == 0) {
        if (key == GLUT_KEY_LEFT) {
            MoveTaxi(taxiRow, taxiCol - 1);
        } else if (key == GLUT_KEY_RIGHT) {
            MoveTaxi(taxiRow, taxiCol + 1);
        } else if (key == GLUT_KEY_UP) {
            MoveTaxi(taxiRow - 1, taxiCol);
        } else if (key == GLUT_KEY_DOWN) {
            MoveTaxi(taxiRow + 1, taxiCol);
        }
        if (taxiColor == 1) {
            taxiWait = 1;    // yellow is fast
        } else {
            taxiWait = 3;    // red is slow
        }
    }
    glutPostRedisplay();
}

// ============================================================
//  PrintableKeys
//
//  Called automatically when a regular key (a letter, number,
//  Enter, Escape, etc.) is pressed.
//
//  key  -> ASCII code of the key pressed
//  x, y -> mouse position when the key was pressed (pixels)
// ============================================================
void PrintableKeys(unsigned char key, int x, int y) {

    // Press Escape (ASCII 27) to close the game
    if (key == 27) {
       DeletePassengers();
       DeleteCars();
       DeleteBoard();
       exit(0);
    }

    // Press 'b' or 'B' to place a bomb (placeholder – add your logic here)
    if (key == 'b' || key == 'B') {
        cout << "Bomb placed at (" << carX << ", " << carY << ")" << endl;
    }
    // Typing the name
    if (gameState == 4) {
        if (key == 13 && playerName.length() > 0) {          // 13 = Enter
            gameState = 2;
            startTime = time(0);    // NEW: the clock starts now
        } else if (key == 8 && playerName.length() > 0) {    // 8 = Backspace
            playerName.erase(playerName.length() - 1);
        } else if (isalpha(key) && playerName.length() < 10) {
            playerName = playerName + char(key);
        }
        glutPostRedisplay();
        return;   // don't run the other keys while typing
    }
    // Menu keys
    if (gameState == 0 && key == '1') {
        gameState = 3;   // go to taxi color screen
    }
    if (gameState == 0 && key == '2') {
        gameState = 1;   // show leaderboard
        LoadScores();    // NEW
    }
    if (gameState == 1 && (key == 'm' || key == 'M')) {
        gameState = 0;   // back to menu
    }
        // Taxi color keys
    if (gameState == 3 && (key == 'y' || key == 'Y')) {
        taxiColor = 1;   // yellow
        gameState = 4;   // start playing
    }
    if (gameState == 3 && (key == 'r' || key == 'R')) {
        taxiColor = 2;   // red
        gameState = 4;
    }
    if (gameState == 3 && (key == 'x' || key == 'X')) {
        taxiColor = GetRandInRange(1, 3);   // random: 1 or 2 (the max, 3, is never picked)
        gameState = 4;
    }
    // A turns AUTO mode on and off
    if (gameState == 2 && (key == 'a' || key == 'A')) {
        autoMode = !autoMode;    // ! flips true and false
    }
    
    // Spacebar: drop off if carrying someone, otherwise pick up
    if (gameState == 2 && key == ' ') {
        if (hasPassenger) {
            DropOff();
        } else {
            PickUp();
        }
    }
    glutPostRedisplay();    // redraw the screen after the key press
}


// ============================================================
//  Timer
//
//  Called automatically at a regular interval (every 100 ms
//  by default, which is about 10 times per second).
//
//  Use this function to:
//    - Move objects automatically
//    - Check for collisions
//    - Update the score
//    - Spawn enemies
//
//  Do NOT remove the glutTimerFunc call at the bottom –
//  it schedules the next Timer call.
// ============================================================
void Timer(int unused) {
    if (gameState == 2) {
        timeLeft = 180 - (time(0) - startTime);
        if (timeLeft <= 0) {
            timeLeft = 0;
            SaveScore();
            gameState = 5;
        }
    }

    if (gameState == 2) {
        if (taxiWait > 0) {
            taxiWait--;
        }
        carTick++;
        if (carTick >= carWait) {
            MoveCars();
            carTick = 0;
        }
        if (autoMode && taxiWait == 0) {      // NEW: taxi drives itself
            AutoMove();
            if (taxiColor == 1) {
                taxiWait = 1;
            } else {
                taxiWait = 3;
            }
        }                                     // NEW ends
    }
    glutTimerFunc(100, Timer, 0);
    glutPostRedisplay();
}

// ============================================================
//  MouseMoved
//
//  Called automatically when the mouse moves inside the window
//  WITHOUT any button being held down.
//
//  x, y -> current mouse position in window pixels
//  Note: y = 0 is the TOP of the window (opposite of drawing coords)
// ============================================================
void MouseMoved(int x, int y) {
    // Uncomment the line below to print mouse position to the terminal:
    // cout << "Mouse at (" << x << ", " << y << ")" << endl;
    glutPostRedisplay();
}


// ============================================================
//  MousePressedAndMoved
//
//  Called automatically when the mouse moves inside the window
//  WITH a button held down (i.e. click-and-drag).
//
//  x, y -> current mouse position in window pixels
// ============================================================
void MousePressedAndMoved(int x, int y) {
    // Uncomment the line below to print mouse position to the terminal:
    // cout << "Dragging at (" << x << ", " << y << ")" << endl;
    glutPostRedisplay();
}


// ============================================================
//  MouseClicked
//
//  Called automatically when a mouse button is pressed or
//  released inside the game window.
//
//  button -> which button: GLUT_LEFT_BUTTON or GLUT_RIGHT_BUTTON
//  state  -> GLUT_DOWN (pressed) or GLUT_UP (released)
//  x, y   -> mouse position when the click happened (pixels)
// ============================================================
void MouseClicked(int button, int state, int x, int y) {

    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        cout << "Left click at (" << x << ", " << y << ")" << endl;
    }
    else if (button == GLUT_RIGHT_BUTTON && state == GLUT_DOWN) {
        cout << "Right click at (" << x << ", " << y << ")" << endl;
    }

    glutPostRedisplay();
}


// ============================================================
//  main
//
//  This is where the program starts.
//  It sets up the window and registers all the callback
//  functions above so the library knows which function to call
//  for drawing, key presses, mouse events, and the timer.
//
//  You generally do NOT need to change this function.
// ============================================================
int main(int argc, char* argv[]) {

    int windowWidth  = 1020;
    int windowHeight = 840;

    InitRandomizer();                              // seed the random number generator

    glutInit(&argc, argv);                         // initialize the graphics library
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);  // use double-buffering for smooth animation
    glutInitWindowPosition(50, 50);                // position of the window on screen
    glutInitWindowSize(windowWidth, windowHeight); // size of the window in pixels
    glutCreateWindow("Rush Hour - Department of Computing"); // window title bar text
    SetCanvasSize(windowWidth, windowHeight);      // set up the coordinate system

    // Tell the library which functions to call for each event:
    glutDisplayFunc(GameDisplay);           // draw the scene
    glutSpecialFunc(NonPrintableKeys);      // arrow keys, F-keys, etc.
    glutKeyboardFunc(PrintableKeys);        // letters, numbers, Escape, etc.
    glutMouseFunc(MouseClicked);            // mouse button clicks
    glutPassiveMotionFunc(MouseMoved);      // mouse movement (no button held)
    glutMotionFunc(MousePressedAndMoved);   // mouse movement (button held down)
    glutTimerFunc(100, Timer, 0);           // start the timer (fires every 100 ms)

    // Hand control to the library – it will call our functions as needed.
    // This line never returns.
    CreateBoard();
    PlaceObstacles();
    CreatePassengers();
    for (int i = 0; i < 3; i++) AddCar();
    glutMainLoop();

    return 0;
}
