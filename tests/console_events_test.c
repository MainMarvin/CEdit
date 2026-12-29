#include <stdio.h>
#include <windows.h>

int main(void)
{
    HANDLE hInput = GetStdHandle(STD_INPUT_HANDLE);

    DWORD originalMode;
    DWORD eventsRead;

    //Save the original console input settings
    if(!GetConsoleMode(hInput, &originalMode)){
        printf("Could not get console mode. \n");
        return 1;
    }

    //Enable window resize events
    DWORD newMode = originalMode | ENABLE_WINDOW_INPUT;

    if(!SetConsoleMode(hInput, newMode)){
        printf("Could not set console mode. \n");
        return 1;
    }

    printf("Console Event Tester\n");
    printf("Resize the terminal or press keys.\n");
    printf("Press ESC to exit. \n\n");

    INPUT_RECORD event;

    int running= 1;

    while (running)
    {
        if(!ReadConsoleInput(
            hInput,
            &event,
            1,
            &eventsRead))
        {
            printf("Could not read console input.\n");
            break;
        }

        switch(event.EventType)
        {
            case KEY_EVENT:

                if(event.Event.KeyEvent.bKeyDown)
                {
                    WORD key = event.Event.KeyEvent.wVirtualKeyCode;

                    //Escape closes the program
                    if(key == VK_ESCAPE)
                    {
                        running = 0;
                    }
                    else
                    {
                        printf("Keybroad event: %u\n", key);
                    }
                }

                break;

            case WINDOW_BUFFER_SIZE_EVENT:

                printf(
                    "Buffer resized: %d colums, %d rows\n",
                    event.Event.WindowBufferSizeEvent.dwSize.X,
                    event.Event.WindowBufferSizeEvent.dwSize.Y
                );

                break;

            default:
                //Ignore other events for now
                break;
        }
    }

    // Restore original console settings
    SetConsoleMode(hInput, originalMode);

    printf("Event tester finished. \n");

    return 0;
    
}