#include "server/test.h"
#pragma comment(lib, "winmm.lib")
#include <windows.h>

int main()
{
    timeBeginPeriod(1);
    test::test();
    timeEndPeriod(1);
	return 0;
}