/*
 * COSC2396 - Assignment 2: Tic-Tac-Toe Game
 * 
 * Description: Advanced Tic-Tac-Toe game using process creation and signal mechanism.
 *              Both players can play as X's and O's. First player to get 3-in-a-row wins.
 * 
 * Author: [Your Name]
 * Date: November 2025
 * 
 * Compilation: gcc -o tictactoe COSC2396-Assignment2-YourName.c -Wall
 * Execution: ./tictactoe
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <string.h>

/*==============================================================================
 * GLOBAL VARIABLES
 ============================================================================/

char board[3][3];           // 3x3 Tic-Tac-Toe board
pid_t child_pid;            // Child process ID
volatile sig_atomic_t child_choice = 0;  // 0=not set, 1=X, 2=O
volatile sig_atomic_t game_over_flag = 0;
int move_count = 0;         // Total moves made

/*==============================================================================
 * FUNCTION PROTOTYPES
 ============================================================================/

// Board management functions
void init_board(void);
void print_board(void);
void place_mark(int pos, char mark);
int find_empty_from(int start);

// Game logic functions
int check_winner(void);
int is_board_full(void);

// Signal handlers
void parent_signal_handler(int sig);
void child_signal_handler(int sig);

// Process functions
void parent_process(void);
void child_process(void);

/*==============================================================================
 * BOARD MANAGEMENT FUNCTIONS
 ============================================================================/

/**
 * Initialize the 3x3 board with empty spaces
 */
void init_board(void) {
    int i, j;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            board[i][j] = ' ';
        }
    }
    move_count = 0;
}

/**
 * Print the current state of the board
 */
void print_board(void) {
    int i;
    printf("\n");
    printf("=========================\n");
    printf("   Tic-Tac-Toe Board\n");
    printf("=========================\n");
    printf("     0   1   2\n");
    printf("   +---+---+---+\n");
    
    for (i = 0; i < 3; i++) {
        printf(" %d | %c | %c | %c |\n", i, board[i][0], board[i][1], board[i][2]);
        printf("   +---+---+---+\n");
    }
    
    printf("Move count: %d/9\n", move_count);
    printf("=========================\n\n");
}

/**
 * Place a mark (X or O) at the specified position
 * @param pos: Position on board (0-8)
 * @param mark: Character to place ('X' or 'O')
 */
void place_mark(int pos, char mark) {
    int i, j;
    
    if (pos < 0 || pos > 8) {
        printf("ERROR: Invalid position %d\n", pos);
        return;
    }
    
    i = pos / 3;
    j = pos % 3;
    
    if (board[i][j] != ' ') {
        printf("WARNING: Position %d already occupied!\n", pos);
        return;
    }
    
    board[i][j] = mark;
    move_count++;
}

/**
 * Find an empty box starting from the given position
 * Searches sequentially: start, start+1, start+2, ... wrapping around
 * @param start: Starting position (0-8)
 * @return: Position of empty box, or -1 if board is full
 */
int find_empty_from(int start) {
    int offset, pos, i, j;
    
    for (offset = 0; offset < 9; offset++) {
        pos = (start + offset) % 9;
        i = pos / 3;
        j = pos % 3;
        
        if (board[i][j] == ' ') {
            return pos;
        }
    }
    
    return -1;  // Board is full
}

/*==============================================================================
 * GAME LOGIC FUNCTIONS
 ============================================================================/

/**
 * Check if there is a winner on the board
 * @return: 1 if winner found, 0 otherwise
 */
int check_winner(void) {
    int i;
    
    // Check all rows
    for (i = 0; i < 3; i++) {
        if (board[i][0] != ' ' && 
            board[i][0] == board[i][1] && 
            board[i][1] == board[i][2]) {
            return 1;
        }
    }
    
    // Check all columns
    for (i = 0; i < 3; i++) {
        if (board[0][i] != ' ' && 
            board[0][i] == board[1][i] && 
            board[1][i] == board[2][i]) {
            return 1;
        }
    }
    
    // Check diagonal (top-left to bottom-right)
    if (board[0][0] != ' ' && 
        board[0][0] == board[1][1] && 
        board[1][1] == board[2][2]) {
        return 1;
    }
    
    // Check diagonal (top-right to bottom-left)
    if (board[0][2] != ' ' && 
        board[0][2] == board[1][1] && 
        board[1][1] == board[2][0]) {
        return 1;
    }
    
    return 0;
}

/**
 * Check if the board is completely filled
 * @return: 1 if board is full, 0 otherwise
 */
int is_board_full(void) {
    return (move_count >= 9);
}

/*==============================================================================
 * SIGNAL HANDLERS
 ============================================================================/

/**
 * Parent process signal handler
 * Handles signals from child process
 * @param sig: Signal number (SIGUSR1 or SIGUSR2)
 */
void parent_signal_handler(int sig) {
    if (sig == SIGUSR1) {
        // Child wants to place X
        child_choice = 1;
    } else if (sig == SIGUSR2) {
        // Child wants to place O
        child_choice = 2;
    }
}

/**
 * Child process signal handler
 * Handles signals from parent process
 * @param sig: Signal number (SIGUSR1 or SIGUSR2)
 */
void child_signal_handler(int sig) {
    time_t current_time;
    
    if (sig == SIGUSR1) {
        // Parent requests child's move (Step C1-C2)
        current_time = time(NULL);
        
        printf("[CHILD %d] Received move request from parent\n", getpid());
        
        if (current_time % 2 == 0) {
            // Even second - child wants X
            printf("[CHILD %d] Time is EVEN (%ld sec) - I choose X\n", 
                   getpid(), (long)current_time);
            kill(getppid(), SIGUSR1);  // Send SIGUSR1 for X
        } else {
            // Odd second - child wants O
            printf("[CHILD %d] Time is ODD (%ld sec) - I choose O\n", 
                   getpid(), (long)current_time);
            kill(getppid(), SIGUSR2);  // Send SIGUSR2 for O
        }
        
    } else if (sig == SIGUSR2) {
        // Game over signal from parent (Step C3)
        printf("\n");
        printf("╔════════════════════════════════════╗\n");
        printf("║   [CHILD] GAME OVER SIGNAL         ║\n");
        printf("╚════════════════════════════════════╝\n");
        
        // Determine outcome based on move count
        // Parent makes odd moves (1, 3, 5, 7, 9)
        // Child makes even moves (2, 4, 6, 8)
        
        if (move_count == 9 && !check_winner()) {
            printf("[CHILD %d] 🤝 It's a DRAW! Well played!\n", getpid());
        } else if (move_count % 2 == 0) {
            // Last move was child's (even move count) and there's a winner
            printf("[CHILD %d] 🎉🎊 VICTORY! I WON! 🏆\n", getpid());
        } else {
            // Last move was parent's (odd move count) and there's a winner
            printf("[CHILD %d] 😞 I lost... Better luck next time!\n", getpid());
        }
        
        printf("[CHILD %d] Terminating gracefully...\n\n", getpid());
        
        // Terminate child process
        exit(0);
    }
}

/*==============================================================================
 * PROCESS FUNCTIONS
 ============================================================================/

/**
 * Parent process main logic
 * Controls game flow, makes moves, and communicates with child
 */
void parent_process(void) {
    struct sigaction sa;
    time_t current_time;
    int r, empty_pos;
    char parent_mark, child_mark;
    
    // Setup signal handlers for SIGUSR1 and SIGUSR2
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = parent_signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    
    if (sigaction(SIGUSR1, &sa, NULL) == -1) {
        perror("sigaction SIGUSR1");
        exit(1);
    }
    
    if (sigaction(SIGUSR2, &sa, NULL) == -1) {
        perror("sigaction SIGUSR2");
        exit(1);
    }
    
    // Print game header
    printf("\n");
    printf("╔════════════════════════════════════════════╗\n");
    printf("║   TIC-TAC-TOE GAME STARTED                 ║\n");
    printf("║   Advanced Version with Process Signals    ║\n");
    printf("╚════════════════════════════════════════════╝\n\n");
    
    printf("[PARENT %d] I am the parent process\n", getpid());
    printf("[PARENT %d] Child process PID: %d\n\n", getpid(), child_pid);
    
    sleep(1);  // Give child time to setup signal handlers
    
    // Main game loop
    while (!game_over_flag) {
        
        /*======================================================================
         * STEP P1 & P2: PARENT MAKES ITS MOVE
         ====================================================================/
        
        printf("──────────────────────────────────────\n");
        printf("[PARENT %d] My turn to move!\n", getpid());
        
        // Get current time
        current_time = time(NULL);
        
        // Call random number between 0-8
        r = rand() % 9;
        printf("[PARENT %d] Random number generated: %d\n", getpid(), r);
        
        // Find empty position starting from r
        empty_pos = find_empty_from(r);
        
        if (empty_pos == -1) {
            printf("[PARENT %d] ERROR: No empty spaces found!\n", getpid());
            break;
        }
        
        // Decide X or O based on current time
        if (current_time % 2 == 0) {
            parent_mark = 'X';
            printf("[PARENT %d] Time is EVEN (%ld sec) - Placing X\n", 
                   getpid(), (long)current_time);
        } else {
            parent_mark = 'O';
            printf("[PARENT %d] Time is ODD (%ld sec) - Placing O\n", 
                   getpid(), (long)current_time);
        }
        
        // Place the mark
        place_mark(empty_pos, parent_mark);
        printf("[PARENT %d] Placed '%c' at position %d (row %d, col %d)\n", 
               getpid(), parent_mark, empty_pos, empty_pos / 3, empty_pos % 3);
        
        print_board();
        
        /*======================================================================
         * STEP P6: CHECK FOR WINNER OR DRAW AFTER PARENT'S MOVE
         ====================================================================/
        
        if (check_winner()) {
            printf("\n");
            printf("╔════════════════════════════════════╗\n");
            printf("║   🏆 PARENT WINS! 🏆               ║\n");
            printf("╚════════════════════════════════════╝\n\n");
            game_over_flag = 1;
            kill(child_pid, SIGUSR2);  // Notify child
            break;
        }
        
        if (is_board_full()) {
            printf("\n");
            printf("╔════════════════════════════════════╗\n");
            printf("║   🤝 GAME IS A DRAW! 🤝            ║\n");
            printf("╚════════════════════════════════════╝\n\n");
            game_over_flag = 1;
            kill(child_pid, SIGUSR2);  // Notify child
            break;
        }
        
        /*======================================================================
         * STEP P3: REQUEST CHILD'S MOVE
         ====================================================================/
        
        printf("──────────────────────────────────────\n");
        printf("[PARENT %d] Requesting child's move...\n", getpid());
        
        child_choice = 0;  // Reset child's choice
        kill(child_pid, SIGUSR1);  // Send SIGUSR1 to request move
        
        sleep(1);  // Wait for child to respond
        
        /*======================================================================
         * STEP P4: PLACE CHILD'S MARK
         ====================================================================/
        
        // Determine child's choice
        if (child_choice == 1) {
            child_mark = 'X';
        } else if (child_choice == 2) {
            child_mark = 'O';
        } else {
            printf("[PARENT %d] WARNING: Child didn't respond, defaulting to X\n", 
                   getpid());
            child_mark = 'X';
        }
        
        printf("[PARENT %d] Child wants to place: %c\n", getpid(), child_mark);
        
        // Generate random position for child
        r = rand() % 9;
        printf("[PARENT %d] Random number for child: %d\n", getpid(), r);
        
        // Find empty position
        empty_pos = find_empty_from(r);
        
        if (empty_pos == -1) {
            printf("[PARENT %d] ERROR: No empty space for child!\n", getpid());
            break;
        }
        
        // Place child's mark
        place_mark(empty_pos, child_mark);
        printf("[PARENT %d] Placed child's '%c' at position %d (row %d, col %d)\n", 
               getpid(), child_mark, empty_pos, empty_pos / 3, empty_pos % 3);
        
        print_board();
        
        /*======================================================================
         * STEP P6: CHECK FOR WINNER OR DRAW AFTER CHILD'S MOVE
         ====================================================================/
        
        if (check_winner()) {
            printf("\n");
            printf("╔════════════════════════════════════╗\n");
            printf("║   🎊 CHILD WINS! 🎊                ║\n");
            printf("╚════════════════════════════════════╝\n\n");
            game_over_flag = 1;
            kill(child_pid, SIGUSR2);  // Notify child
            break;
        }
        
        if (is_board_full()) {
            printf("\n");
            printf("╔════════════════════════════════════╗\n");
            printf("║   🤝 GAME IS A DRAW! 🤝            ║\n");
            printf("╚════════════════════════════════════╝\n\n");
            game_over_flag = 1;
            kill(child_pid, SIGUSR2);  // Notify child
            break;
        }
        
        sleep(1);  // Pause between rounds for readability
    }
    
    // Wait for child process to terminate
    printf("[PARENT %d] Waiting for child to terminate...\n", getpid());
    wait(NULL);
    
    printf("\n");
    printf("╔════════════════════════════════════════════╗\n");
    printf("║   GAME ENDED - Thank you for playing!      ║\n");
    printf("╚════════════════════════════════════════════╝\n\n");
}

/**
 * Child process main logic
 * Waits for signals from parent and responds accordingly
 */
void child_process(void) {
    struct sigaction sa;
    
    // Setup signal handlers for SIGUSR1 and SIGUSR2
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = child_signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    
    if (sigaction(SIGUSR1, &sa, NULL) == -1) {
        perror("sigaction SIGUSR1");
        exit(1);
    }
    
    if (sigaction(SIGUSR2, &sa, NULL) == -1) {
        perror("sigaction SIGUSR2");
        exit(1);
    }
    
    printf("[CHILD %d] I am the child process\n", getpid());
    printf("[CHILD %d] My parent is PID: %d\n", getpid(), getppid());
    printf("[CHILD %d] Ready and waiting for signals...\n\n", getpid());
    
    // Wait for signals indefinitely
    while (1) {
        pause();  // Suspend execution until signal is received
    }
}

/*==============================================================================
 * MAIN FUNCTION
 ============================================================================/

/**
 * Main entry point of the program
 * Creates child process and starts the game
 */
int main(void) {
    
    // Seed random number generator with current time
    srand(time(NULL));
    
    // Step P0: Initialize the board
    init_board();
    
    printf("\n");
    printf("════════════════════════════════════════\n");
    printf("  COSC2396 - Tic-Tac-Toe Assignment 2\n");
    printf("  Process Communication Using Signals\n");
    printf("════════════════════════════════════════\n");
    
    // Create child process using fork()
    child_pid = fork();
    
    if (child_pid < 0) {
        // Fork failed
        perror("Fork failed");
        exit(1);
        
    } else if (child_pid == 0) {
        // Child process code
        child_process();
        
    } else {
        // Parent process code
        parent_process();
    }
    
    return 0;
}

/*==============================================================================
 * END OF FILE
 ============================================================================/