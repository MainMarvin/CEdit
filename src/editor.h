#ifndef EDITOR_H
#define EDITOR_h

void initEditor(void);
void drawEditor(void);
int processKeypress(void);
int shouldQuit(void);
void shutdownEditor(void);
void insertCharacter(char c);
void deleteCharacter(void);
void deleteForward(void);
void updateViewport(void);

#endif