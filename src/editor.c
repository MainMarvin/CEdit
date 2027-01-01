#include <stdio.h>
#include <windows.h>
#include <conio.h>
#include "editor.h"
#include <stdlib.h>
#include <string.h>
#define HEADER_HEIGHT 3
#define WELCOME_HEIGHT 2
#define DOCUMENT_START 6
#define FOOTER_HEIGHT 2

typedef struct{
    char *chars;
    int length;
} EditorRow;

EditorRow *rows = NULL;
int numRows = 0;
int cursorX = 0;
int cursorY = 0;
int rowOffset = 0;
int screenHeight = 0;
int screenTop = 0;
HANDLE hInput;
DWORD originaInputMode;
int preferredColumn = 0;

void initEditor(void)
{
    hInput = GetStdHandle(STD_INPUT_HANDLE);

    //Save the original console input settings
    if(!GetConsoleMode(hInput, &originaInputMode))
    {
        printf("Could not get console input mode.\n");
        exit(1);
    }

    //Enable window resize events
    DWORD newMode = originaInputMode | ENABLE_WINDOW_INPUT;

    if(!SetConsoleMode(hInput, newMode))
    {
        printf("Could not set console input mode. \n");
        exit(1);
    }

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
        
        if(cursorY >= numRows - 1){
            return;
        }

        //Get the next row
        EditorRow *nextRow = &rows[cursorY + 1];

        int currentLength = row->length;
        int nextLength = nextRow->length;

        //Expand the current row to hold both rows
        char *newChars = realloc(
            row->chars,
            currentLength + nextLength + 1
        );

        if(newChars == NULL)
        {
            printf("Memory reallocation failed!\n");
            return;
        }

        row->chars = newChars;

        //Append the next row's text
        memcpy(
            &row->chars[currentLength],
            nextRow->chars,
            nextLength + 1
        );

        row->length += nextLength;

        // Free the next row's character buffer
        free(nextRow->chars);

        // Remove the next row from the array
        memmove(
            &rows[cursorY + 1],
            &rows[cursorY + 2],
            (numRows - cursorY - 2) * sizeof(EditorRow)
        );

        numRows--;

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
    CONSOLE_SCREEN_BUFFER_INFO screenInfo;

    GetConsoleScreenBufferInfo(hConsole, &screenInfo);

    screenTop = screenInfo.srWindow.Top;

    screenHeight = screenInfo.srWindow.Bottom - screenInfo.srWindow.Top + 1;
    int visibleRows = screenHeight - DOCUMENT_START - FOOTER_HEIGHT - 1;
    
    if(visibleRows < 1){
        visibleRows = 1;
    }

    //Draw the header
    clearLine(hConsole, (SHORT)(screenTop + 0));
    SetConsoleCursorPosition(hConsole, (COORD){0, (SHORT)(screenTop + 0)});
    printf("==================================");

    clearLine(hConsole, (SHORT)(screenTop + 1));
    SetConsoleCursorPosition(hConsole, (COORD){0, (SHORT)(screenTop + 1)});
    printf("              CEdit 0.1");

    clearLine(hConsole, (SHORT)(screenTop + 2));
    SetConsoleCursorPosition(hConsole, (COORD){0, (SHORT)(screenTop + 2)});
    printf("==================================");
    
    clearLine(hConsole, (SHORT)(screenTop + 4));
    SetConsoleCursorPosition(hConsole, (COORD){0, (SHORT)(screenTop + 4)});
    printf("Welcome to CEdit!");

    clearLine(hConsole, (SHORT)(screenTop + 5));
    SetConsoleCursorPosition(hConsole, (COORD){0, (SHORT)(screenTop + 5)});
    printf("Your own text editor written in C.");

    //Clear only the visible document area
    for (int i = 0; i < visibleRows; i++)
    {
        clearLine(hConsole, (SHORT)(screenTop + DOCUMENT_START + i));
    }

    //Draw current document rows
    for(int i = 0; i < visibleRows; i++)
    {
        int documentRow = i + rowOffset;

        if(documentRow >= numRows)
        {
            break;
        }
        COORD position = {0, (SHORT)(screenTop + DOCUMENT_START + i)};
        SetConsoleCursorPosition(hConsole, position);

        printf("%d | %s", documentRow + 1, rows[documentRow].chars);
    }
    //Calculate footer position
    SHORT footerRow = (SHORT)(screenTop + screenHeight - FOOTER_HEIGHT);

    // Draw document information
    clearLine(hConsole, footerRow);
    SetConsoleCursorPosition(hConsole, (COORD){0, footerRow});

    printf("==================================");

    clearLine(hConsole, footerRow + 1);
    SetConsoleCursorPosition(hConsole, (COORD){0, footerRow + 1});
    printf("Document contains %d lines.", numRows);

    //Restor the text cursor
    COORD cursorPosition = {
        (SHORT)(4 + cursorX), 
        (SHORT)(screenTop + DOCUMENT_START + cursorY - rowOffset)
    };

    SetConsoleCursorPosition(hConsole, cursorPosition);
}

void updateViewport(void)
{

    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO screenInfo;

    // Get the lasted terminal dimensions
    if(!GetConsoleScreenBufferInfo(hConsole, &screenInfo)){
        return;
    }

    screenHeight = screenInfo.srWindow.Bottom - screenInfo.srWindow.Top + 1;

    int visibleRows = screenHeight - DOCUMENT_START - FOOTER_HEIGHT - 1;

    if(visibleRows < 1)
    {
        visibleRows = 1;
    }
    
   //Cursor moved above the visible area
    if(cursorY < rowOffset)
    {
        rowOffset = cursorY;
    } else if (cursorY >= rowOffset + visibleRows)
    {
        rowOffset = cursorY - visibleRows + 1;
    }

    //Prevent scrolling beyoned the document
    int maxOffSet = numRows - visibleRows;

    //Edge Cases:
    if(maxOffSet < 0){
        maxOffSet = 0;
    }

    if(rowOffset > maxOffSet){
        rowOffset = maxOffSet;
    }

    if(rowOffset < 0){
        rowOffset = 0;
    }
    
}

void shutdownEditor (void)
{
    //Restore console settings
    SetConsoleMode(hInput, originaInputMode);

    for(int i = 0; i < numRows; i++){
        free(rows[i].chars);
    }
}

int processKeypress(void)
{
    
    INPUT_RECORD event;
    DWORD eventsRead;

    while(1)
    {
        if(!ReadConsoleInput(hInput, &event, 1, &eventsRead)){
            return 0;
        }

        //Handle keyboard events
        if(event.EventType == KEY_EVENT)
        {
            KEY_EVENT_RECORD keyEvent = event.Event.KeyEvent;

            //Ignore key releases
            if(!keyEvent.bKeyDown){
                continue;
            }

            WORD key = keyEvent.wVirtualKeyCode;
            char c = (char)keyEvent.uChar.AsciiChar;

            if(key == VK_ESCAPE){
                return 0;
            }

            if(key == VK_BACK)
            {

                deleteCharacter();
                preferredColumn = cursorX;
                return 1;

            }

            if(key == VK_DELETE)
            {
                deleteForward();
                preferredColumn = cursorX;
                return 1;
            }

            if(key == VK_RETURN)
            {

                insertNewLine();
                preferredColumn = cursorX;
                return 1;

            }

            if(key ==  VK_TAB)
            {
                if(cursorX % 4 == 0)
                {
                    insertCharacter(' ');
                    insertCharacter(' ');
                    insertCharacter(' ');
                    insertCharacter(' ');
                }else{
                    while(cursorX % 4 != 0){
                        insertCharacter(' ');
                    }
                }

                preferredColumn = cursorX;

                return 1;
        
            }

            // Left arrow Key logic 
            if(key == VK_LEFT)
            {   
                //If at the begin of line go to next line
                if(cursorX > 0){

                    cursorX--;

                } else if(cursorY > 0){
                    
                    cursorY--;
                    cursorX = rows[cursorY].length;
                    
                }
                preferredColumn = cursorX;

            }   //Right arrow key logic  
                else if (key == VK_RIGHT)
            {
                if(cursorX < rows[cursorY].length)
                {
                    cursorX++;
                }
                    else if(cursorY < numRows - 1) 
                {
                    cursorY++;
                    cursorX = 0;
                }

                preferredColumn = cursorX;

            }   //Up arrow key logic
                else if (key == VK_UP && cursorY > 0)
            {

                cursorY--;
                
                if(preferredColumn > rows[cursorY].length)
                {
                    cursorX = rows[cursorY].length;
                }
                else
                {
                    cursorX = preferredColumn;
                }
            }   //Down arrow key logic
                else if (key == VK_DOWN && cursorY < numRows - 1) 
            {
                cursorY++;

                if(preferredColumn > rows[cursorY].length)
                {
                    cursorX = rows[cursorY].length;
                }
                else
                {
                    cursorX = preferredColumn;
                }
                

            }
                else if (key == VK_HOME)
            {
                cursorX = 0;
                preferredColumn = cursorX;
            }
                else if (key == VK_END)
            {
                cursorX = rows[cursorY].length;
                preferredColumn = cursorX;
            }
                else if (c >= 32 && c <= 126)
            {
                insertCharacter(c);
                preferredColumn = cursorX;
            }

            return 1;

        }

        // Handle terminal resizing
        if(event.EventType == WINDOW_BUFFER_SIZE_EVENT){
            return 1;
        }
    }
    
    
}