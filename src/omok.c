#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <conio.h>
#include <windows.h>

#define BOARD_SIZE 19 /* 오목판 가로/세로 크기 (19x19) */
#define WIN_COUNT  5  /* 승리 조건: 연속된 같은 돌 개수 */

/* Windows 콘솔 _getch() 키 코드 상수 */
#define KEY_ESC   27
#define KEY_UP    72
#define KEY_DOWN  80
#define KEY_LEFT  75
#define KEY_RIGHT 77
#define KEY_ENTER 13
#define KEY_SPACE 32

/* 칸의 상태 및 돌 색깔 구분 */
typedef enum {
    EMPTY = 0,
    BLACK = 1,
    WHITE = 2
} Stone;

/* 오목판 위 행(row), 열(col) 좌표 */
typedef struct {
    int row;
    int col;
} Point;

/* 게임 전체 상태 및 착수 이력 관리 구조체 */
typedef struct {
    Stone board[BOARD_SIZE][BOARD_SIZE];      /* 현재 판 배치 상태 */
    Point history[BOARD_SIZE * BOARD_SIZE];   /* 착수 순서대로 기록한 좌표 배열 */
    Stone currentTurn;                        /* 현재 둘 차례 (BLACK 또는 WHITE) */
    Point cursor;                             /* 현재 선택 커서 위치 */
    Point lastMove;                           /* 직전에 놓인 돌 좌표 */
    int hasLastMove;                          /* 마지막 착수 표시 활성 여부 (0: 없음, 1: 있음) */
    int moveCount;                            /* 지금까지 둔 총 수순(착수 횟수) */
} OmokGame;

/* 콘솔 커서를 좌측 상단 (0, 0)으로 이동시켜 화면 깜빡임을 줄임 */
void moveCursorTopLeft(void) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    COORD pos = {0, 0};
    SetConsoleCursorPosition(hOut, pos);
}

/* 게임판, 커서, 마지막 착수 정보, 이동 기록을 초기 상태로 맞춤 */
void initGame(OmokGame *game) {
    int r, c;
    for (r = 0; r < BOARD_SIZE; r++) {
        for (c = 0; c < BOARD_SIZE; c++) {
            game->board[r][c] = EMPTY; /* 모든 칸을 빈칸으로 초기화 */
        }
    }
    game->currentTurn = BLACK;         /* 흑돌(○)이 먼저 시작 */
    game->cursor.row = BOARD_SIZE / 2; /* 중앙 행에서 커서 시작 */
    game->cursor.col = BOARD_SIZE / 2; /* 중앙 열에서 커서 시작 */
    game->lastMove.row = -1;
    game->lastMove.col = -1;
    game->hasLastMove = 0;
    game->moveCount = 0;
}

/* 19x19 오목판과 현재 커서, 마지막 착수 돌을 콘솔에 출력 */
void printBoard(const OmokGame *game, int showCursor) {
    int r, c;

    /* 전체 화면을 지우지 않고 커서만 (0, 0)으로 옮겨 덮어씀 */
    moveCursorTopLeft();
    printf("    ");
    for (c = 0; c < BOARD_SIZE; c++) {
        printf("%2d ", c); /* 상단 열 번호 출력 */
    }
    printf("\n");

    for (r = 0; r < BOARD_SIZE; r++) {
        printf("%2d  ", r); /* 좌측 행 번호 출력 */
        for (c = 0; c < BOARD_SIZE; c++) {
            /* 게임 종료 후(showCursor == 0)에는 커서 표시를 숨김 */
            int isCur = showCursor && (r == game->cursor.row && c == game->cursor.col);
            int isLast = game->hasLastMove && (r == game->lastMove.row && c == game->lastMove.col);

            /* 커서 표시를 최우선으로 두고, 그다음 마지막 착수 돌을 표시 */
            if (game->board[r][c] == BLACK) {
                if (isCur) {
                    printf("[○]");
                } else if (isLast) {
                    printf("<○>");
                } else {
                    printf(" ○ ");
                }
            } else if (game->board[r][c] == WHITE) {
                if (isCur) {
                    printf("[●]");
                } else if (isLast) {
                    printf("<●>");
                } else {
                    printf(" ● ");
                }
            } else {
                printf(isCur ? "[+]" : " . ");
            }
        }
        printf("\n");
    }
    printf("\n");
}

/* 차례 표시용 플레이어 안내 문자열 반환 */
const char *playerName(Stone s) {
    return (s == BLACK) ? "사용자 1 (흑돌 ○)" : "사용자 2 (백돌 ●)";
}

/* 좌표가 오목판 범위 안이고 해당 칸이 비어 있는지 확인 */
int isValidMove(const OmokGame *game, Point pt) {
    if (pt.row < 0 || pt.row >= BOARD_SIZE || pt.col < 0 || pt.col >= BOARD_SIZE) {
        return 0;
    }
    return game->board[pt.row][pt.col] == EMPTY;
}

/* start 위치에서 (dRow, dCol) 방향으로 이어진 같은 색 돌 개수를 셈 */
int countDirection(const OmokGame *game, Point start, int dRow, int dCol) {
    int count = 0;
    int r = start.row + dRow;
    int c = start.col + dCol;
    Stone target = game->board[start.row][start.col];

    /* 판 경계를 벗어나거나 다른 돌/빈칸을 만나면 중단 */
    while (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE &&
           game->board[r][c] == target) {
        count++;
        r += dRow;
        c += dCol;
    }
    return count;
}

/* 마지막 착수(lastMove)를 기준으로 4개 축(가로, 세로, 양 대각선)의 연속 돌 수 확인 */
int checkWin(const OmokGame *game, Point lastMove) {
    /* 0: 가로, 1: 세로, 2: 좌상->우하 대각선, 3: 우상->좌하 대각선 */
    const int dirRow[4] = {0, 1, 1,  1};
    const int dirCol[4] = {1, 0, 1, -1};
    int i;

    for (i = 0; i < 4; i++) {
        /* 방금 둔 돌(1개) + 정방향 개수 + 반대방향 개수 */
        int total = 1
                  + countDirection(game, lastMove,  dirRow[i],  dirCol[i])
                  + countDirection(game, lastMove, -dirRow[i], -dirCol[i]);
        if (total >= WIN_COUNT) {
            return 1;
        }
    }
    return 0;
}

/* 직전 착수를 취소하고 이전 차례와 마지막 돌 표시를 복구 */
int undoMove(OmokGame *game) {
    Point prev;
    if (game->moveCount <= 0) {
        return 0; /* 무를 수 있는 착수가 없음 */
    }
    game->moveCount--;
    prev = game->history[game->moveCount];
    game->board[prev.row][prev.col] = EMPTY; /* 돌 제거 */
    game->cursor = prev;                     /* 커서를 방금 취소한 자리로 이동 */
    game->currentTurn = (game->currentTurn == BLACK) ? WHITE : BLACK; /* 차례 복구 */

    /* 남은 착수가 있으면 그 직전 수를 마지막 착수 돌로 다시 지정 */
    if (game->moveCount > 0) {
        game->lastMove = game->history[game->moveCount - 1];
        game->hasLastMove = 1;
    } else {
        game->lastMove.row = -1;
        game->lastMove.col = -1;
        game->hasLastMove = 0;
    }
    return 1;
}

/* 게임 종료 후 방향키(←/→) 또는 Y/N 입력으로 재시작 여부를 선택 */
int askReplay(void) {
    int choice = 1; /* 1: 예(재시작), 0: 아니오(종료) */

    system("cls"); /* 판 출력 화면과 메뉴 길이가 다르므로 한 번 지움 */
    while (1) {
        int ch;
        moveCursorTopLeft();
        printf("=== 게임 종료 ===\n");
        printf("게임을 다시 시작하시겠습니까?\n\n");
        if (choice == 1) {
            printf("  [> 예 (Y) <]     아니오 (N)\n\n");
        } else {
            printf("     예 (Y)     [> 아니오 (N) <]\n\n");
        }
        printf("방향키(←/→) 또는 Y/N 선택 후 Enter (ESC: 종료)\n");

        ch = _getch();
        if (ch == 224 || ch == 0) { /* 방향키 등 확장 키 접두사 처리 */
            ch = _getch();          /* 실제 방향키 코드 읽기 */
            if (ch == KEY_LEFT || ch == KEY_RIGHT) {
                choice = (choice == 1) ? 0 : 1;
            }
        } else if (ch == KEY_ENTER || ch == KEY_SPACE) {
            return choice;
        } else if (ch == KEY_ESC) {
            return 0;
        } else {
            char lower = (char)tolower((unsigned char)ch);
            if (lower == 'y') return 1;
            if (lower == 'n') return 0;
        }
    }
}

int main(void) {
    OmokGame game;
    int replay = 1;

    system("cls");

    while (replay) {
        int gameOver = 0;
        int exitRequested = 0;
        const char *msg = "방향키: 이동 | Enter/Space: 착수 | U: 무르기 | ESC: 종료";
        initGame(&game);
        system("cls"); /* 새 판 시작 시 이전 판 잔상 제거 */

        while (!gameOver && !exitRequested) {
            int ch;
            printBoard(&game, 1);
            printf("[%s] 현재 위치: (%d, %d) | 수순: %d\n",
                   playerName(game.currentTurn), game.cursor.row, game.cursor.col, game.moveCount);
            printf("%s\n", msg);
            msg = "방향키: 이동 | Enter/Space: 착수 | U: 무르기 | ESC: 종료";

            ch = _getch();
            if (ch == 224 || ch == 0) { /* 확장 키 입력 시 두 번째 바이트가 실제 키 코드 */
                ch = _getch();
                /* 판 바깥으로 커서가 나가지 않도록 범위 제한 */
                if (ch == KEY_UP && game.cursor.row > 0) {
                    game.cursor.row--;
                } else if (ch == KEY_DOWN && game.cursor.row < BOARD_SIZE - 1) {
                    game.cursor.row++;
                } else if (ch == KEY_LEFT && game.cursor.col > 0) {
                    game.cursor.col--;
                } else if (ch == KEY_RIGHT && game.cursor.col < BOARD_SIZE - 1) {
                    game.cursor.col++;
                }
            } else if (ch == KEY_ESC) {
                exitRequested = 1;
            } else if (ch == 'u' || ch == 'U') {
                if (undoMove(&game)) {
                    msg = "직전 착수를 무르고 차례를 되돌렸습니다.";
                } else {
                    msg = "무를 수 있는 착수 기록이 없습니다.";
                }
            } else if (ch == KEY_ENTER || ch == KEY_SPACE) {
                if (!isValidMove(&game, game.cursor)) {
                    msg = "이미 돌이 놓인 자리입니다! 다른 위치를 선택하세요.";
                    continue;
                }

                /* 착수 반영 및 이력/마지막 수 갱신 */
                game.board[game.cursor.row][game.cursor.col] = game.currentTurn;
                game.history[game.moveCount] = game.cursor;
                game.moveCount++;
                game.lastMove = game.cursor;
                game.hasLastMove = 1;

                if (checkWin(&game, game.cursor)) {
                    printBoard(&game, 0);
                    printf("승리! 승자는 [%s] 입니다!\n", playerName(game.currentTurn));
                    printf("아무 키나 누르면 종료 메뉴로 이동합니다.\n");
                    _getch();
                    gameOver = 1;
                } else if (game.moveCount >= BOARD_SIZE * BOARD_SIZE) {
                    /* 19x19 = 361칸이 모두 채워졌을 때 무승부 처리 */
                    printBoard(&game, 0);
                    printf("모든 칸이 채워져 무승부입니다!\n");
                    printf("아무 키나 누르면 종료 메뉴로 이동합니다.\n");
                    _getch();
                    gameOver = 1;
                } else {
                    /* 다음 차례로 턴 전환 */
                    game.currentTurn = (game.currentTurn == BLACK) ? WHITE : BLACK;
                }
            }
        }

        if (exitRequested) {
            replay = 0;
        } else {
            replay = askReplay();
        }
    }

    system("cls");
    printf("오목 프로그램을 종료합니다. 수고하셨습니다!\n");
    return 0;
}
