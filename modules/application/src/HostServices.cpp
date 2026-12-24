// SPDX-License-Identifier: MIT
#include "CNAUI/application/HostServices.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#if defined(_WIN32)
#include <windows.h>

#include <shellapi.h>
#else
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
extern char** environ; // NOLINT
#endif
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

namespace cnaui::application
{
    namespace
    {
        /// The length of "https:" and the like; 0 without a scheme.
        std::size_t schemeOf(const std::string& uri)
        {
            const auto colon = uri.find(':');
            if (colon == std::string::npos || colon == 0 || std::isalpha(static_cast<unsigned char>(uri[0])) == 0)
                return 0;
            const bool valid = std::all_of(uri.begin(), uri.begin() + static_cast<std::ptrdiff_t>(colon), [](unsigned char c) { return std::isalnum(c) != 0 || c == '+' || c == '-' || c == '.'; });
            return valid ? colon + 1 : 0;
        }

        std::string addressOf(const std::filesystem::path& directory)
        {
            constexpr char digits[] = "0123456789ABCDEF";
            const auto path = directory.generic_u8string();
            // As Java writes the URI of a file: "file:/home/a%20b/", "file:/C:/x/" (JavaFX 21, HostLab).
            std::string result = path.starts_with(u8"/") ? "file:" : "file:/";
            for (const char8_t c : path)
            {
                const auto byte = static_cast<unsigned char>(c);
                if (byte < 0x80 && (std::isalnum(byte) != 0 || std::string_view("/-._~:").find(static_cast<char>(byte)) != std::string_view::npos))
                    result += static_cast<char>(byte);
                else
                    ((result += '%') += digits[byte >> 4]) += digits[byte & 15];
            }
            return result.ends_with('/') ? result : result + '/';
        }

        /// Takes "." and ".." out of a path.
        std::string normalized(const std::string& path)
        {
            std::vector<std::string> parts;
            std::string last;
            for (std::size_t at = 0; at <= path.size();)
            {
                const auto end = std::min(path.find('/', at), path.size());
                last = path.substr(at, end - at);
                if (last == "..")
                {
                    if (parts.size() > 1)
                        parts.pop_back();
                }
                else if (last != ".")
                    parts.push_back(last);
                at = end + 1;
            }
            std::string result;
            for (std::size_t i = 0; i < parts.size(); ++i)
                result += (i > 0 ? "/" : "") + parts[i];
            return (last == "." || last == "..") && !result.ends_with('/') ? result + '/' : result;
        }
    }

    void HostServices::showDocument(const std::string& uri) const
    {
        if (uri.empty() || uri.front() == '-') // not an option of the program
            return;
#if defined(_WIN32)
        const int length = MultiByteToWideChar(CP_UTF8, 0, uri.c_str(), -1, nullptr, 0);
        std::wstring wide(static_cast<std::size_t>(std::max(length, 1)), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, uri.c_str(), -1, wide.data(), length);
        ShellExecuteW(nullptr, L"open", wide.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#else
#if defined(__APPLE__)
        std::string program = "open";
#else
        std::string program = "xdg-open";
#endif
        std::string argument = uri;
        char* arguments[] = {program.data(), argument.data(), nullptr};
        posix_spawn_file_actions_t actions;
        posix_spawn_file_actions_init(&actions);
        posix_spawn_file_actions_addopen(&actions, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
        pid_t child = 0;
        if (posix_spawnp(&child, program.c_str(), &actions, nullptr, arguments, environ) == 0)
            std::thread([child] { waitpid(child, nullptr, 0); }).detach(); // it may stay as long as the document is open
        posix_spawn_file_actions_destroy(&actions);
#endif
    }

    std::string HostServices::getCodeBase() const
    {
        std::error_code error;
#if defined(_WIN32)
        std::wstring buffer(32768, L'\0');
        buffer.resize(GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size())));
        const std::filesystem::path program(buffer);
#elif defined(__APPLE__)
        std::string buffer(4096, '\0');
        auto size = static_cast<std::uint32_t>(buffer.size());
        if (_NSGetExecutablePath(buffer.data(), &size) != 0) // too short: size is what is needed
        {
            buffer.assign(size, '\0');
            _NSGetExecutablePath(buffer.data(), &size);
        }
        const std::filesystem::path program = std::filesystem::weakly_canonical(std::filesystem::path(buffer.c_str()), error);
#else
        const auto program = std::filesystem::read_symlink("/proc/self/exe", error);
#endif
        return program.empty() || error ? getDocumentBase() : addressOf(program.parent_path());
    }

    std::string HostServices::getDocumentBase() const
    {
        std::error_code error;
        const auto directory = std::filesystem::current_path(error);
        return error ? "" : addressOf(directory);
    }

    // As Java's URI.resolve() does it (JavaFX 21, HostLab): a fragment keeps the query of the base, an empty reference or a
    // query alone goes with the directory of the base, an absolute path is taken as it is, and characters that a URI cannot
    // hold are refused.
    std::string HostServices::resolveURI(const std::string& base, const std::string& relative) const
    {
        for (const auto* text : {&base, &relative})
            for (std::size_t i = 0; i < text->size(); ++i)
                if (const auto c = static_cast<unsigned char>((*text)[i]); c <= 0x20 || c == 0x7f || std::string_view("\"<>\\^`{|}").find(static_cast<char>(c)) != std::string_view::npos)
                    throw std::invalid_argument("Illegal character in path at index " + std::to_string(i) + ": " + *text);
        if (schemeOf(relative) > 0)
            return relative;
        const auto scheme = schemeOf(base);
        const bool authority = base.compare(scheme, 2, "//") == 0;
        if (relative.starts_with("//"))
            return base.substr(0, scheme) + relative;
        if (!relative.empty() && relative.front() == '#')
            return base.substr(0, base.find('#')) + relative;
        const auto plain = base.substr(0, base.find_first_of("?#"));
        const auto path = std::min(authority ? plain.find('/', scheme + 2) : scheme, plain.size());
        const auto suffix = std::min(relative.find_first_of("?#"), relative.size());
        const auto directory = plain.substr(path, plain.find_last_of('/') == std::string::npos || plain.find_last_of('/') < path ? 0 : plain.find_last_of('/') + 1 - path);
        if (!relative.empty() && relative.front() == '/')
            return plain.substr(0, path) + relative;
        const std::string joined = (directory.empty() && authority ? "/" : directory) + relative.substr(0, suffix);
        return plain.substr(0, path) + normalized(joined) + relative.substr(suffix);
    }
}
