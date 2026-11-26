#include <windows.h>

void execute(const char *command)
{
    WinExec(command, SW_SHOW);
}