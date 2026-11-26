#include <Windows.h>

#pragma comment(lib, "User32.lib")

int pmsg(int argc, char** argv)
{
    if (argc > 1)
    {
        MessageBoxA(NULL, argv[1], "MSG", MB_OK);
    }

    return 0;
}