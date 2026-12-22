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
}

void insertCharacter(char c)
{
    EditorRow *row = &rows[0];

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
    EditorRow *row = &rows[0];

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

void drawEditor(void)
{
    system("cls");
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    COORD position = {0,0};

    SetConsoleCursorPosition(hConsole,position);

    printf("==================================\n");
    printf("              CEdit 0.1           \n");
    printf("==================================\n");
    
    printf("Welcome to CEdit!\n");
    printf("Your own text editor written in C. \n\n");

    for (int i = 0; i < numRows; i++){
        printf("%d | %s\n", i + 1, rows[i].chars);
    }

    printf("==================================\n");
    printf("Document contains %d lines.\n", numRows);
    COORD cursorPosition = {
        (SHORT)(4 + cursorX), 6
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

    // Insert ordinary characters
    if(key == 0 || key == 224){
        int arrowKey = _getch();

        //Left arrow
        if(arrowKey == 75 && cursorX > 0)
        {
            cursorX--;
        }
        

        //Right arrow
        if(arrowKey == 77 && cursorX < rows[0].length)
        {
            cursorX++;
        }

        return 1;
    }

    if(key >= 32 && key <= 126){
        insertCharacter((char)key);
    }

    return 1;
    
}