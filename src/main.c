#include "editor.h"

int main(void){
    initEditor();

    drawEditor();

    while(processKeypress())
    {
        // Continue waiting for keyboard input
        updateViewport();
        drawEditor();
    }

    shutdownEditor();
    
    return 0;
}