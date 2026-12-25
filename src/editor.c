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

EditorRow *rows = NULL;
int numRows = 0;
int cursorX = 0;
int cursorY = 0;
int previousNumRows = 0;
int previousFooterRow = -1;

void initEditor(void)
{
    //Initialize the editor
    const char *initialText[] = {
        "Hello World",
        "This is my editor",
        "Written in C"
    };

    rows = malloc(3 * sizeof(EditorRow));

    if (rows == NULL)
    {
        printf("Memory allocation failed! \n");
        exit(1);
    }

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
    // Normal backspace: delete the character to the left
    if(cursorX > 0){
        EditorRow *row = &rows[cursorY];

        //Shift remaining characters to the left
        memmove(
            &row->chars[cursorX - 1],
            &row->chars[cursorX],
            row->length - cursorX + 1
        );

        row->length--;

        cursorX--;
        return;
    }
    
    // If we're at the beginning of the first row, do nothing
    if(cursorY == 0)
    {
        return;
    }

    // Get the previous and current rows
    EditorRow *previousRow = &rows[cursorY - 1];
    EditorRow *currentRow = &rows[cursorY];

    int previousLength = previousRow->length;
    int currentLength = currentRow->length;

    //Expand the previous row to hold both lines
    char *newChars = realloc(
        previousRow->chars,
        previousLength + currentLength + 1
    );

    if(newChars == NULL){
        printf("Memory reallocation failed!\n");
        return;
    }

    previousRow->chars = newChars;

    //Append the current row's text to the previous row
    memcpy(
        &previousRow->chars[previousLength],
        currentRow->chars,
        currentLength + 1
    );

    previousRow->length += currentLength;

    // free the current row's text
    free(currentRow->chars);

    // Remove the current row from the array
    memmove(
        &rows[cursorY],
        &rows[cursorY + 1],
        (numRows - cursorY - 1) * sizeof(EditorRow)
    );

    numRows--;

    //Move the cursor to where the line were joined
    cursorY--;
    cursorX = previousLength;

}

void deleteForward(void)
{
    EditorRow *row = &rows[cursorY];

    //Nothing to delete if we're at the end of the row
    if(cursorX >= row->length){
        return;
    }

    //Shift everything after the cursor one position left
    memmove(
        &row->chars[cursorX],
        &row->chars[cursorX + 1],
        row->length - cursorX
    );

    row->length--;
}

void insertNewLine(void)
{
    // Get the current row
    EditorRow *currentRow = &rows[cursorY];

    int remainingLength = currentRow->length - cursorX;

    // Allocate memory for the new row
    char *newChars = malloc(remainingLength + 1);

    if(newChars == NULL)
    {
        printf("Memory allocation failed\n");
        return;
    }

    //Copy text after cursor into new row
    memcpy(
        newChars,
        &currentRow->chars[cursorX],
        remainingLength + 1
    );

    // Expand the row array
    EditorRow *newRows = realloc(
        rows,
        (numRows + 1) * sizeof(EditorRow)
    );

    if(newRows == NULL)
    {
        printf("Row allocation failed\n");
        free(newChars);
        return;
    }

    rows = newRows;

    // Shift rows below the cursor down
    memmove(
        &rows[cursorY + 2],
        &rows[cursorY + 1],
        (numRows - cursorY - 1) * sizeof(EditorRow)
    );

    //Reacquire the current row after realloc
    currentRow = &rows[cursorY];

    //Shorten the original row
    currentRow->chars[cursorX] = '\0';
    currentRow->length = cursorX;

    // Initialize the new row
    rows[cursorY + 1].chars = newChars;
    rows[cursorY + 1].length = remainingLength;

    numRows++;
    cursorY++;
    cursorX = 0;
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

    // Clear the row positions from the previous render
    for(int i = 0; i < numRows; i++)
    {
        clearLine(hConsole, (SHORT)(6 + i));
    }
    
    //Clear rows that disappeared
    for (int i = numRows; i < previousNumRows; i++)
    {
        clearLine(hConsole, (SHORT)(6 + i));
    }

    if(previousFooterRow >= 0)
    {
        clearLine(hConsole, (SHORT)previousFooterRow);
        clearLine(hConsole, (SHORT)(previousFooterRow + 1));
    }

    //Draw current document rows
    for(int i = 0; i < numRows; i++)
    {
        COORD position = {0, (SHORT)(6 + i)};
        SetConsoleCursorPosition(hConsole, position);

        printf("%d | %s", i + 1, rows[i].chars);
    }
    //Calculate footer position
    SHORT footerRow = (SHORT)(6 + numRows + 1);

    // Draw document information
    clearLine(hConsole, footerRow);
    SetConsoleCursorPosition(hConsole, (COORD){0, footerRow});

    printf("==================================");

    clearLine(hConsole, footerRow + 1);
    SetConsoleCursorPosition(hConsole, (COORD){0, footerRow + 1});

    printf("Document contains %d lines.", numRows);

    //Remember the footer position
    previousFooterRow = footerRow;

    //Restor the text cursor
    COORD cursorPosition = {
        (SHORT)(4 + cursorX), 
        (SHORT)(6 + cursorY)
    };

    SetConsoleCursorPosition(hConsole, cursorPosition);
    previousNumRows = numRows;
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

        if(arrowKey == 83)
        {
            deleteForward();
        }

        return 1;
    }

    if(key == 13)
    {
        insertNewLine();
        return 1;
    }

    if(key >= 32 && key <= 126){
        insertCharacter((char)key);
    }

    return 1;
    
}