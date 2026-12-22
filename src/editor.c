#include <stdio.h>
#include <windows.h>
#include <conio.h>
#include "editor.h"
#include <stdlib.h>
#include <string.h>

typedef struct{
    char *chars;
    int length;
} EditorRow;

EditorRow rows[3];
int numRows = 0;
int cursorX = 0;
int cursorY = 0;

void initEditor(void)
{
    //Initialize the editor
    const char *initialText[] = {
        "Hello World",
        "This is my editor",
        "Written in C"
    };

    numRows = 3;

    for (int i = 0; i < numRows; i++){
        rows[i].length = strlen(initialText[i]);

        rows[i].chars = malloc(
            (rows[i].length + 1) * sizeof(char)
        );

        if(rows[i].chars == NULL){
            printf("Memory Allocation failed\n");
            exit(1);
        }

        strcpy(rows[i].chars, initialText[i]);
    }

    cursorX = 0;
    cursorY = 0;
}

void insertCharacter(char c)
{
    EditorRow *row = &rows[cursorY];

    char *newChars = realloc( 
        row->chars,
        (row->length + 2) * sizeof(char)
    );

    if(newChars == NULL){
        printf("Memory reallocation failed!\n");
        return;
    }

    row->chars = newChars;

    //Shift characters to the right
    memmove(
        &row->chars[cursorX + 1],
        &row->chars[cursorX],
        row->length - cursorX + 1
    );
    
    // Insert the new character
    row->chars[cursorX] = c;

    row->length++;
    cursorX++;
}

void deleteCharacter(void)
{
    EditorRow *row = &rows[cursorY];

    //Don't delete if the row is empty
    if( cursorX == 0)
    {
        return;
    }

    //Shift remaining characters to the left
    memmove(
        &row->chars[cursorX - 1],
        &row->chars[cursorX],
        row->length - cursorX + 1
    );

    row->length--;

    cursorX--;


}

void clearLine(HANDLE hConsole, SHORT y)
{
    CONSOLE_SCREEN_BUFFER_INFO screenInfo;

    GetConsoleScreenBufferInfo(hConsole, &screenInfo);
    
    COORD position ={0, y};

    DWORD written;

    FillConsoleOutputCharacterA(
        hConsole,
        ' ',
        screenInfo.dwSize.X,
        position,
        &written
    );


}

void drawEditor(void)
{
    
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);

    //Draw the header
    clearLine(hConsole, 0);
    SetConsoleCursorPosition(hConsole, (COORD){0, 0});
    printf("==================================");

    clearLine(hConsole, 1);
    SetConsoleCursorPosition(hConsole, (COORD){0, 1});
    printf("              CEdit 0.1");

    clearLine(hConsole, 2);
    SetConsoleCursorPosition(hConsole, (COORD){0, 2});
    printf("==================================");
    
    clearLine(hConsole, 4);
    SetConsoleCursorPosition(hConsole, (COORD){0, 4});
    printf("Welcome to CEdit!");

    clearLine(hConsole, 5);
    SetConsoleCursorPosition(hConsole, (COORD){0, 5});
    printf("Your own text editor written in C.");

    for (int i = 0; i < numRows; i++)
    {
        clearLine(hConsole, (SHORT)(6 + i));

        COORD position = {0, (SHORT)(6 + i)};
        SetConsoleCursorPosition(hConsole, position);

        printf("%d | %s\n", i + 1, rows[i].chars);
    }


    // Draw document information
    clearLine(hConsole, 10);
    SetConsoleCursorPosition(hConsole, (COORD){0, 10});

    printf("==================================");

    clearLine(hConsole, 11);
    SetConsoleCursorPosition(hConsole, (COORD){0, 11});

    printf("Document contains %d lines.\n", numRows);

    //Restor the text cursor
    COORD cursorPosition = {
        (SHORT)(4 + cursorX), 
        (SHORT)(6 + cursorY)
    };

    SetConsoleCursorPosition(hConsole, cursorPosition);
}

void shutdownEditor (void){
    for(int i = 0; i < numRows; i++){
        free(rows[i].chars);
    }
}

int processKeypress(void)
{
    //Handle keyboard input
    int key = _getch();

    if(key == 27)
    {
        return 0;
    }

    // Backspace will be implemented later
    if (key == 8){
        deleteCharacter();
        return 1;
    }

    // Handle Special keys
    if(key == 0 || key == 224){
        int arrowKey = _getch();

        //Left arrow
        if(arrowKey == 75 && cursorX > 0)
        {
            cursorX--;
        }
        

        //Right arrow
        if(arrowKey == 77 && cursorX < rows[cursorY].length)
        {
            cursorX++;
        }

        // Up arrow
        if(arrowKey == 72 && cursorY > 0)
        {
            cursorY--;

            if(cursorX > rows[cursorY].length)
            {
                cursorX = rows[cursorY].length;
            }
        }

        // Down arrow
        if(arrowKey == 80 && cursorY < numRows - 1)
        {
            cursorY++;

            if(cursorX > rows[cursorY].length)
            {
                cursorX = rows[cursorY].length;
            }
        }

        return 1;
    }

    if(key >= 32 && key <= 126){
        insertCharacter((char)key);
    }

    return 1;
    
}