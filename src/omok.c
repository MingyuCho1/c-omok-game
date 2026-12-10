#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <conio.h>
#include <windows.h>

#define BOARD_SIZE 19
#define WIN_COUNT  5

#define KEY_UP    72
#define KEY_DOWN  80
#define KEY_LEFT  75
#define KEY_RIGHT 77
#define KEY_ENTER 13
#define KEY_SPACE 32

typedef enum {
    EMPTY = 0,
    BLACK = 1,
    WHITE = 2
} Stone;

typedef struct {
    int row;
    int col;
} Point;

typedef struct {
    Stone board[BOARD_SIZE][BOARD_SIZE];
    Stone currentTurn;
    Point cursor;
    int moveCount;
} OmokGame;

void initGame(OmokGame *game) {
    int r, c;
    for (r = 0; r < BOARD_SIZE; r++) {
        for (c = 0; c < BOARD_SIZE; c++) {
            game->board[r][c] = EMPTY;
        }
    }
    game->currentTurn = BLACK;
    game->cursor.row = BOARD_SIZE / 2;
    game->cursor.col = BOARD_SIZE / 2;
    game->moveCount = 0;
}

void clearInputBuffer(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        ;
    }
}

void printBoard(const OmokGame *game, int showCursor) {
    int r, c;

    system("cls");
    printf("    ");
    for (c = 0; c < BOARD_SIZE; c++) {
        printf("%2d ", c);
    }
    printf("\n");

    for (r = 0; r < BOARD_SIZE; r++) {
        printf("%2d  ", r);
        for (c = 0; c < BOARD_SIZE; c++) {
            int isCur = showCursor && (r == game->cursor.row && c == game->cursor.col);

            if (game->board[r][c] == BLACK) {
                printf(isCur ? "[●]" : " ● ");
            } else if (game->board[r][c] == WHITE) {
                printf(isCur ? "[○]" : " ○ ");
            } else {
                printf(isCur ? "[+]" : " . ");
            }
        }
        printf("\n");
    }
    printf("\n");
}

const char *playerName(Stone s) {
    return (s == BLACK) ? "사용자 1 (흑돌 ●)" : "사용자 2 (백돌 ○)";
}

int isValidMove(const OmokGame *game, Point pt) {
    if (pt.row < 0 || pt.row >= BOARD_SIZE || pt.col < 0 || pt.col >= BOARD_SIZE) {
        return 0;
    }
    return game->board[pt.row][pt.col] == EMPTY;
}

int countDirection(const OmokGame *game, Point start, int dRow, int dCol) {
    int count = 0;
    int r = start.row + dRow;
    int c = start.col + dCol;
    Stone target = game->board[start.row][start.col];

    while (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE &&
           game->board[r][c] == target) {
        count++;
        r += dRow;
        c += dCol;
    }
    return count;
}

int checkWin(const OmokGame *game, Point lastMove) {
    const int dirRow[4] = {0, 1, 1,  1};
    const int dirCol[4] = {1, 0, 1, -1};
    int i;

    for (i = 0; i < 4; i++) {
        int total = 1
                  + countDirection(game, lastMove,  dirRow[i],  dirCol[i])
                  + countDirection(game, lastMove, -dirRow[i], -dirCol[i]);
        if (total >= WIN_COUNT) {
            return 1;
        }
    }
    return 0;
}

int askReplay(void) {
    char ans = '\0';
    while (1) {
        printf("게임을 다시 하시겠습니까? (y/n): ");
        if (scanf(" %c", &ans) != 1) {
            clearInputBuffer();
            continue;
        }
        clearInputBuffer();

        ans = (char)tolower((unsigned char)ans);
        if (ans == 'y') return 1;
        if (ans == 'n') return 0;
        printf("잘못된 입력입니다. y 또는 n을 입력해주세요.\n");
    }
}

int main(void) {
    OmokGame game;

    do {
        int gameOver = 0;
        const char *msg = "방향키로 이동 후 Enter 또는 Space로 돌을 놓으세요.";
        initGame(&game);

        while (!gameOver) {
            int ch;
            printBoard(&game, 1);
            printf("[%s] 현재 위치: (%d, %d)\n", playerName(game.currentTurn), game.cursor.row, game.cursor.col);
            printf("%s\n", msg);
            msg = "방향키로 이동 후 Enter 또는 Space로 돌을 놓으세요.";

            ch = _getch();
            if (ch == 224 || ch == 0) {
                ch = _getch();
                if (ch == KEY_UP && game.cursor.row > 0) {
                    game.cursor.row--;
                } else if (ch == KEY_DOWN && game.cursor.row < BOARD_SIZE - 1) {
                    game.cursor.row++;
                } else if (ch == KEY_LEFT && game.cursor.col > 0) {
                    game.cursor.col--;
                } else if (ch == KEY_RIGHT && game.cursor.col < BOARD_SIZE - 1) {
                    game.cursor.col++;
                }
            } else if (ch == KEY_ENTER || ch == KEY_SPACE) {
                if (!isValidMove(&game, game.cursor)) {
                    msg = "이미 돌이 놓인 자리입니다! 다른 위치를 선택하세요.";
                    continue;
                }

                game.board[game.cursor.row][game.cursor.col] = game.currentTurn;
                game.moveCount++;

                if (checkWin(&game, game.cursor)) {
                    printBoard(&game, 0);
                    printf("승리! 승자는 [%s] 입니다!\n", playerName(game.currentTurn));
                    gameOver = 1;
                } else if (game.moveCount >= BOARD_SIZE * BOARD_SIZE) {
                    printBoard(&game, 0);
                    printf("모든 칸이 채워져 무승부입니다!\n");
                    gameOver = 1;
                } else {
                    game.currentTurn = (game.currentTurn == BLACK) ? WHITE : BLACK;
                }
            }
        }
    } while (askReplay());

    printf("오목 프로그램을 종료합니다. 수고하셨습니다!\n");
    return 0;
}
