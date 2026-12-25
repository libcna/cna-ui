// SPDX-License-Identifier: MIT
// Puts the DejaVu fonts into the library's read-only data.
#include "BundledFonts.hpp"

#if defined(__EMSCRIPTEN__)
// WebAssembly has no assembler directive that includes a file: the compiler embeds the fonts, from the directory that
// the build gives it with --embed-dir.
namespace
{
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wc++26-extensions"
    constexpr unsigned char regular[] = {
#embed "DejaVuSans.ttf"
    };
    constexpr unsigned char bold[] = {
#embed "DejaVuSans-Bold.ttf"
    };
#pragma clang diagnostic pop
}

namespace cnaui::detail
{
    std::span<const unsigned char> bundledRegular() { return regular; }
    std::span<const unsigned char> bundledBold() { return bold; }
}
#else

#if !defined(__GNUC__)
#error "CNAUI: embedding the default font needs GCC or Clang (.incbin)"
#endif

#if defined(__APPLE__)
#define CNAUI_SECTION ".const_data\n"
#define CNAUI_SYMBOL(name) "_" name
#define CNAUI_RESTORE ".text\n"
#elif defined(_WIN32)
#define CNAUI_SECTION ".section .rdata,\"dr\"\n"
#define CNAUI_SYMBOL(name) name
#define CNAUI_RESTORE ".text\n"
#else
#define CNAUI_SECTION ".pushsection .rodata\n"
#define CNAUI_SYMBOL(name) name
#define CNAUI_RESTORE ".popsection\n"
#endif

#define CNAUI_EMBED(name, file)                                                                                       \
    __asm__(CNAUI_SECTION ".balign 16\n.globl " CNAUI_SYMBOL(name) "\n" CNAUI_SYMBOL(name) ":\n.incbin \"" file "\"\n" \
            ".globl " CNAUI_SYMBOL(name) "_end\n" CNAUI_SYMBOL(name) "_end:\n.byte 0\n" CNAUI_RESTORE)

CNAUI_EMBED("cnaui_dejavu_sans", CNAUI_FONT_DIR "/DejaVuSans.ttf");
CNAUI_EMBED("cnaui_dejavu_sans_bold", CNAUI_FONT_DIR "/DejaVuSans-Bold.ttf");

extern "C"
{
    extern const unsigned char cnaui_dejavu_sans[];
    extern const unsigned char cnaui_dejavu_sans_end[];
    extern const unsigned char cnaui_dejavu_sans_bold[];
    extern const unsigned char cnaui_dejavu_sans_bold_end[];
}

namespace cnaui::detail
{
    std::span<const unsigned char> bundledRegular() { return {cnaui_dejavu_sans, cnaui_dejavu_sans_end}; }
    std::span<const unsigned char> bundledBold() { return {cnaui_dejavu_sans_bold, cnaui_dejavu_sans_bold_end}; }
}
#endif
