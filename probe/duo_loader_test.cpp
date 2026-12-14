#include <windows.h>
#include <shvi/shvi.h>
#include <cstdio>
static shvi_script_fn entry;
static void* loaded;
int main(int argc,char** argv) {
    if (argc != 2) return 1;
    HMODULE library = LoadLibraryA(argv[1]);
    if (!library) return 2;
    auto load = reinterpret_cast<int (*)(const shvi_api*)>(GetProcAddress(library,"shvi_plugin_load"));
    if (!load) return 3;
    shvi_api api{};
    api.size = sizeof(api);
    if (load(&api) != SHVI_E_ABI_MISMATCH) return 4;
    api.abi_major = SHVI_ABI_MAJOR;
    api.abi_minor = SHVI_ABI_MINOR;
    api.log = [](const char* line){ std::puts(line); };
    api.native_exists = [](uint64_t){ return 0; };
    api.script_register = [](void* mod,shvi_script_fn fn,void*) {
        loaded = mod;
        entry = fn;
        return int(SHVI_OK);
    };
    if (load(&api) != SHVI_OK || !entry || !loaded) return 5;
    // SHVI_THIS_MODULE points at a per-module anchor in ABI 1.7.
    HMODULE owner{};
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            static_cast<LPCSTR>(loaded), &owner) || owner != library) return 6;
    FreeLibrary(library);
    return 0;
}
