// SPDX-License-Identifier: MIT
#include "SystemClipboard.hpp"

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <vector>

#include "CNA/Input/Clipboard.hpp"
#include "CNAUI/detail/ClipboardExchange.hpp"

#if defined(_WIN32)
#include <windows.h>
#elif defined(__unix__) || defined(__APPLE__)
#include <dlfcn.h>
#endif

namespace cnaui::cna
{
    using scene::input::ClipboardContent;
    using scene::input::DataFormat;

    namespace
    {
        /// The clipboard functions of SDL, found in the running program as in NativeWindows.cpp: CNA's clipboard knows
        /// text alone.
        struct Sdl
        {
            using Provide = const void* (*)(void*, const char*, std::size_t*);
            using Cleanup = void (*)(void*);
            bool (*setData)(Provide, Cleanup, void*, const char**, std::size_t) = nullptr;
            void* (*getData)(const char*, std::size_t*) = nullptr;
            bool (*hasData)(const char*) = nullptr;
            char** (*mimeTypes)(std::size_t*) = nullptr;
            bool (*hasText)() = nullptr;
            void (*release)(void*) = nullptr;
            std::uint32_t (*wasInit)(std::uint32_t) = nullptr;

            Sdl()
            {
#if defined(_WIN32)
                HMODULE library = ::GetModuleHandleW(L"SDL3.dll");
                if (library == nullptr)
                    library = ::GetModuleHandleW(nullptr);
                const auto find = [library](const char* name) { return library != nullptr ? reinterpret_cast<void*>(::GetProcAddress(library, name)) : nullptr; };
#elif defined(__unix__) || defined(__APPLE__)
                const auto find = [](const char* name) { return ::dlsym(RTLD_DEFAULT, name); };
#else
                const auto find = [](const char*) -> void* { return nullptr; };
#endif
                setData = reinterpret_cast<decltype(setData)>(find("SDL_SetClipboardData"));
                getData = reinterpret_cast<decltype(getData)>(find("SDL_GetClipboardData"));
                hasData = reinterpret_cast<decltype(hasData)>(find("SDL_HasClipboardData"));
                mimeTypes = reinterpret_cast<decltype(mimeTypes)>(find("SDL_GetClipboardMimeTypes"));
                hasText = reinterpret_cast<decltype(hasText)>(find("SDL_HasClipboardText"));
                release = reinterpret_cast<decltype(release)>(find("SDL_free"));
                wasInit = reinterpret_cast<decltype(wasInit)>(find("SDL_WasInit"));
            }
            [[nodiscard]] bool works() const
            {
                constexpr std::uint32_t video = 0x20; // SDL_INIT_VIDEO
                return setData != nullptr && getData != nullptr && hasData != nullptr && mimeTypes != nullptr && hasText != nullptr && release != nullptr && wasInit != nullptr &&
                       (wasInit(video) & video) != 0;
            }
        };
        const Sdl& sdl()
        {
            static const Sdl functions;
            return functions;
        }

        /// A content that is on the clipboard of the system, with the bytes made of it once they are asked for.
        struct Offer
        {
            ClipboardContent content;
            std::vector<std::string> types;
            std::vector<const char*> names;
            std::map<std::string, std::string, std::less<>> bytes;
        };
        /// The content of this program that is on the clipboard, until SDL lets it go: when this program or another
        /// one puts something else there.
        Offer* ours = nullptr;
        /// Whether this program has emptied the clipboard of the system for a content that others cannot read (formats
        /// of its own alone): that content is this program's until something appears there.
        bool ownOnly = false;

        const void* provide(void* userdata, const char* mimeType, std::size_t* size)
        {
            auto& offer = *static_cast<Offer*>(userdata);
            *size = 0;
            if (mimeType == nullptr)
                return nullptr;
            auto found = offer.bytes.find(std::string_view(mimeType));
            if (found == offer.bytes.end())
            {
                auto data = detail::dataOf(offer.content, mimeType);
                if (!data)
                    return nullptr;
                found = offer.bytes.emplace(mimeType, std::move(*data)).first;
            }
            *size = found->second.size();
            return found->second.data();
        }
        void cleanup(void* userdata)
        {
            auto* offer = static_cast<Offer*>(userdata);
            if (ours == offer)
                ours = nullptr;
            delete offer;
        }

        std::optional<std::string> fetch(const std::string& mimeType)
        {
            std::size_t size = 0;
            void* data = sdl().getData(mimeType.c_str(), &size);
            if (data == nullptr)
                return std::nullopt;
            std::string bytes(static_cast<const char*>(data), size);
            sdl().release(data);
            return bytes;
        }

        /// The types that the clipboard holds. SDL learns them when the clipboard changes; before that, as when
        /// another program put something there before this one started, the likely ones are asked for.
        std::vector<std::string> offeredTypes()
        {
            std::vector<std::string> types;
            std::size_t count = 0;
            if (char** names = sdl().mimeTypes(&count))
            {
                for (std::size_t i = 0; i < count; ++i)
                    types.emplace_back(names[i]);
                sdl().release(static_cast<void*>(names));
            }
            if (types.empty())
            {
                if (sdl().hasText())
                    types.emplace_back("text/plain;charset=utf-8");
                for (const char* type : {"text/html", "text/uri-list", "image/png", "image/bmp", "image/jpeg"})
                    if (sdl().hasData(type))
                        types.emplace_back(type);
            }
            return types;
        }

        scene::input::Clipboard::Backend throughSdl()
        {
            scene::input::Clipboard::Backend backend;
            backend.foreignFormats = []() -> std::optional<std::set<DataFormat>> {
                if (ours != nullptr)
                    return std::nullopt;
                if (ownOnly)
                {
                    std::size_t count = 0;
                    sdl().release(static_cast<void*>(sdl().mimeTypes(&count)));
                    if (count == 0)
                        return std::nullopt;
                    ownOnly = false;
                }
                const auto types = offeredTypes();
                return detail::formatsOf(types, fetch);
            };
            backend.read = [](const DataFormat& format) { return detail::valueOf(format, offeredTypes(), fetch); };
            backend.write = [](const ClipboardContent& content) {
                auto offer = std::make_unique<Offer>();
                offer->content = content;
                offer->types = detail::mimeTypesOf(content);
                for (const auto& type : offer->types)
                    offer->names.push_back(type.c_str());
                ownOnly = false;
                if (offer->types.empty())
                {
                    // Nothing that others could read: the clipboard of the system is emptied, and the content stays here.
                    const bool cleared = sdl().setData(nullptr, nullptr, nullptr, nullptr, 0);
                    ownOnly = !content.isEmpty();
                    return cleared;
                }
                // SDL gives it back to cleanup(), also when it fails after having taken it.
                Offer* raw = offer.release();
                const bool set = sdl().setData(provide, cleanup, raw, raw->names.data(), raw->names.size());
                if (set)
                    ours = raw;
                return set;
            };
            return backend;
        }

        /// Text alone, through CNA: the content is this program's as long as the text on the clipboard is the one it
        /// put there.
        scene::input::Clipboard::Backend throughCna()
        {
            auto written = std::make_shared<std::optional<std::string>>();
            scene::input::Clipboard::Backend backend;
            backend.foreignFormats = [written]() -> std::optional<std::set<DataFormat>> {
                const std::string text = CNA::Input::Clipboard::GetTextEXT();
                if (written->has_value() && text == **written)
                    return std::nullopt;
                return text.empty() ? std::set<DataFormat>() : std::set<DataFormat>{DataFormat::PLAIN_TEXT};
            };
            backend.read = [](const DataFormat& format) { return format == DataFormat::PLAIN_TEXT ? std::any(CNA::Input::Clipboard::GetTextEXT()) : std::any(); };
            backend.write = [written](const ClipboardContent& content) {
                CNA::Input::Clipboard::SetTextEXT(content.getString());
                *written = content.getString();
                return true;
            };
            return backend;
        }
    }

    scene::input::Clipboard::Backend systemClipboard() { return sdl().works() ? throughSdl() : throughCna(); }
}
