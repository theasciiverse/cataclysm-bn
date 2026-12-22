/* The av start program for Windows, cataclysm-bn.exe beside the game: what
 * the start script asciiverse/cataclysm-bn does on Linux and macOS. It runs
 * cataclysm-bn-curses.exe from its own folder with --basepath (the data
 * beside it) and --userdir %LOCALAPPDATA%\cataclysm-bn\ (saves, options,
 * keymaps, memorials and logs), passes its own arguments on, and returns
 * the game's exit status. TERM is cleared for the game: the curses library
 * then draws through the Windows console instead of looking for a terminal
 * description it does not ship.
 *
 *   clang -O2 -s -municode -o cataclysm-bn.exe asciiverse/launcher.c
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

/* append one argument to cmd, quoted the way CommandLineToArgvW reads it */
static void append_arg(wchar_t *cmd, size_t size, const wchar_t *arg)
{
    size_t n = wcslen(cmd);
    if (n)
        cmd[n++] = L' ';
    cmd[n++] = L'"';
    for (const wchar_t *p = arg;; p++) {
        size_t slashes = 0;
        while (*p == L'\\') {
            slashes++;
            p++;
        }
        if (*p == L'\0') {
            for (size_t i = 0; i < slashes * 2 && n < size - 2; i++)
                cmd[n++] = L'\\';
            break;
        }
        if (*p == L'"') {
            for (size_t i = 0; i < slashes * 2 + 1 && n < size - 2; i++)
                cmd[n++] = L'\\';
        } else {
            for (size_t i = 0; i < slashes && n < size - 2; i++)
                cmd[n++] = L'\\';
        }
        if (n < size - 2)
            cmd[n++] = *p;
    }
    cmd[n++] = L'"';
    cmd[n] = L'\0';
}

int wmain(int argc, wchar_t **argv)
{
    static wchar_t here[MAX_PATH], game[MAX_PATH], state[MAX_PATH];
    static wchar_t basepath[MAX_PATH + 16], userdir[MAX_PATH + 16];
    static wchar_t cmd[32768];

    DWORD len = GetModuleFileNameW(NULL, here, MAX_PATH);
    if (len == 0 || len >= MAX_PATH)
        return 1;
    wchar_t *slash = wcsrchr(here, L'\\');
    if (slash)
        slash[1] = L'\0';
    swprintf(game, MAX_PATH, L"%lscataclysm-bn-curses.exe", here);

    const wchar_t *local = _wgetenv(L"LOCALAPPDATA");
    if (!local || !*local) {
        fwprintf(stderr, L"cataclysm-bn: LOCALAPPDATA is not set\n");
        return 1;
    }
    swprintf(state, MAX_PATH, L"%ls\\cataclysm-bn", local);
    CreateDirectoryW(state, NULL);

    swprintf(basepath, MAX_PATH + 16, L"%ls", here);
    swprintf(userdir, MAX_PATH + 16, L"%ls\\", state);

    cmd[0] = L'\0';
    append_arg(cmd, 32768, game);
    append_arg(cmd, 32768, L"--basepath");
    append_arg(cmd, 32768, basepath);
    append_arg(cmd, 32768, L"--userdir");
    append_arg(cmd, 32768, userdir);
    for (int i = 1; i < argc; i++)
        append_arg(cmd, 32768, argv[i]);

    SetEnvironmentVariableW(L"TERM", NULL);
    SetCurrentDirectoryW(here);

    STARTUPINFOW si = { sizeof si };
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(game, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) {
        fwprintf(stderr, L"cataclysm-bn: cannot start %ls (error %lu)\n",
                 game, GetLastError());
        return 1;
    }
    /* Ctrl+C belongs to the game; the start program just waits for it */
    SetConsoleCtrlHandler(NULL, TRUE);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return (int)code;
}
