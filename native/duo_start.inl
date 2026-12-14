// Select the bundled SDL backend for this launch only. Never modify launcher settings.
static void DuoSelectInput(HINSTANCE self) {
    wchar_t path[1024]{}, host[1024]{};
    auto n = GetModuleFileNameW(self,path,1024);
    auto h = GetModuleFileNameW(nullptr,host,1024);
    if (!n || n >= 960 || !h || h >= 1024) return;
    auto exe = wcsrchr(host,L'\\');
    if (!exe || _wcsicmp(exe+1,L"vodka.exe")) return;
    auto last = wcsrchr(path,L'\\');
    if (!last) return;
    *last=0;
    wchar_t dll[1024]{};
    wcscpy_s(dll,path);
    wcscat_s(dll,L"\\shvi\\plugins\\GTA_VI_DUO.asi");
    if (GetFileAttributesW(dll) == INVALID_FILE_ATTRIBUTES) return;
    wcscpy_s(dll,path);
    wcscat_s(dll,L"\\shvi\\input\\SDL3.dll");
    if (GetFileAttributesW(dll) == INVALID_FILE_ATTRIBUTES) return;
    *wcsrchr(dll,L'\\')=0;
    if (!SetEnvironmentVariableW(L"LARP_SDL_PATH",dll)) return;
    SetEnvironmentVariableW(L"LARP_DUALSENSE",L"0");
    SetEnvironmentVariableW(L"LARP_DS_SDL",L"1");
    SetEnvironmentVariableW(L"VICTORY_SCRIPTHOOK_DIR",path);
    SetEnvironmentVariableW(L"DUO_NATIVE_INPUT",L"1");
}
