#include "coop_ped_bridge.h"
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <cstddef>
#include <cstring>

namespace {
using Byte = unsigned char;
constexpr auto componentRva = 0x5295A0;
constexpr auto variantRva = 0x52DD5F0;
constexpr auto jumpRva = 0x40D8EE0;

// Layout initialized by 0xBC11E0 in build 1794606036.
struct alignas(16) JumpArgs {
    Byte target[24]{};
    unsigned variant{};
    unsigned reserved{};
    unsigned bits{};
    unsigned padding{};
    float scalar = -1.f;
    unsigned tail{};
    const void* extra{};
};
static_assert(offsetof(JumpArgs, variant)==0x18 && offsetof(JumpArgs, scalar)==0x28 &&
              offsetof(JumpArgs, extra)==0x30 && sizeof(JumpArgs)==0x40);

const Byte* gameBase(const void* ped) {
    MEMORY_BASIC_INFORMATION region{};
    if (!VirtualQuery(*static_cast<const void* const*>(ped), &region, sizeof(region))) return nullptr;
    // Vodka maps the console executable itself. Its allocation may be private.
    if (region.State!=MEM_COMMIT || (region.Protect & (PAGE_NOACCESS|PAGE_GUARD))) return nullptr;
    const auto* base = static_cast<const Byte*>(region.AllocationBase);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (!base || dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<=0 || dos->e_lfanew>0x10000) return nullptr;
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base+dos->e_lfanew);
    if (nt->Signature!=IMAGE_NT_SIGNATURE || nt->FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64 ||
        nt->OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
        nt->FileHeader.TimeDateStamp!=1794606036u || nt->OptionalHeader.SizeOfImage<=variantRva+12)
        return nullptr;
    static constexpr Byte component[]{0x48,0x83,0xec,0x28,0xe8,0x17,0x62,0x87,0x04};
    static constexpr Byte variant[]{0x53,0x48,0x83,0xec,0x20,0x89,0xd3,0x31,0xd2};
    static constexpr Byte jump[]{0x56,0x57,0x53,0x48,0x81,0xec,0xf0,0x01,0x00,0x00};
    static constexpr Byte dispatch[]{0xe8,0x96,0x0d,0x00,0x00};
    if (std::memcmp(base+componentRva,component,sizeof(component)) ||
        std::memcmp(base+variantRva,variant,sizeof(variant)) ||
        std::memcmp(base+jumpRva,jump,sizeof(jump)) ||
        std::memcmp(base+0x40D9125,dispatch,sizeof(dispatch))) return nullptr;
    return base;
}
}

bool duo::requestPlayerJump(const void* player, const void* guest, bool moving) {
    if (!player || !guest || player==guest) return false;
    const Byte* base{};
    unsigned id{};
    __try {
        base = gameBase(guest);
        if (!base || gameBase(player)!=base) return false;
        id = *reinterpret_cast<const unsigned*>(static_cast<const Byte*>(guest)+0x9C);
        if (!id || id==*reinterpret_cast<const unsigned*>(static_cast<const Byte*>(player)+0x9C)) return false;
    } __except (GetExceptionCode()==EXCEPTION_ACCESS_VIOLATION ?
                EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return false;
    }
    auto* comp = reinterpret_cast<Byte*(*)(unsigned)>(base+componentRva)(id);
    __try {
        if (!comp || *reinterpret_cast<const void* const*>(comp)!=guest ||
            *reinterpret_cast<const void* const*>(comp+0x460)!=guest) return false;
    } __except (GetExceptionCode()==EXCEPTION_ACCESS_VIOLATION ?
                EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return false;
    }
    JumpArgs args{};
    if (reinterpret_cast<Byte(*)(unsigned,int)>(base+variantRva)(id,0)) args.variant=0x21;
    // Seed the same request as P1. The game adapts the flags to the current stride.
    unsigned flags = moving ? 0x10100u : 0x10180u;
    using Request = Byte(*)(void*, JumpArgs*, unsigned*);
    return reinterpret_cast<Request>(base+jumpRva)(comp+0x10,&args,&flags)!=0;
}
