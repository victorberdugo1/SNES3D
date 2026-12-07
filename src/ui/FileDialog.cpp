#include "ui/FileDialog.h"

#ifdef _WIN32

#include <windows.h>
#include <commdlg.h>

std::optional<std::string> openRomDialog()
{
    char path[MAX_PATH] = {};
    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFilter = "SNES ROM (*.sfc;*.smc)\0*.sfc;*.smc\0All files\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = "Open SNES ROM";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameA(&ofn))
        return std::nullopt;
    return std::string(path);
}

#else

std::optional<std::string> openRomDialog()
{
    return std::nullopt;
}

#endif
