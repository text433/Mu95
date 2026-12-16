// Entry point: SDL_main (Android Java activity / desktop main) -> the game's WinMain.
#include <windows.h>
#include <SDL.h>
#include <SDL_main.h>
#include <string>
#include "mu_platform.h"

int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR szCmdLine, int nCmdShow);

extern "C" int main(int argc, char* argv[])
{
    MuPlatformInit();
    std::string cmd = "main.exe";
    for (int i = 1; i < argc; i++) { cmd += " "; cmd += argv[i]; }
    MuPlatformSetCommandLine(cmd.c_str());
    std::string args = cmd.size() > 8 ? cmd.substr(9) : "";
    int r = WinMain((HINSTANCE)1, NULL, (PSTR)args.c_str(), SW_SHOW);
    SDL_Quit();
    return r;
}
