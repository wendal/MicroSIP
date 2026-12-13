#include "stdafx.h"
#include "ExceptionHelper.h"
#include <stdexcept>
#include <global.h>
#include "MainDlg.h"

#pragma warning(disable: 4297)

extern "C" void ThrowCppRuntimeError(const unsigned char* message)
{
    CStringA* strA = new CStringA(message);
    mainDlg->PostMessage(
        UM_WORKER_ERROR,
        0,
        reinterpret_cast<LPARAM>(strA)
    );
}
