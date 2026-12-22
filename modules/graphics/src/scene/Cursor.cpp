// SPDX-License-Identifier: MIT
#include "CNAUI/scene/ImageCursor.hpp"

#include <algorithm>
#include <map>
#include <stdexcept>

namespace cnaui::scene
{
    namespace
    {
        constexpr std::pair<std::string_view, Cursor::Value> names[] = {
            {"DEFAULT", Cursor::Value::DEFAULT},
            {"CROSSHAIR", Cursor::Value::CROSSHAIR},
            {"TEXT", Cursor::Value::TEXT},
            {"WAIT", Cursor::Value::WAIT},
            {"SW_RESIZE", Cursor::Value::SW_RESIZE},
            {"SE_RESIZE", Cursor::Value::SE_RESIZE},
            {"NW_RESIZE", Cursor::Value::NW_RESIZE},
            {"NE_RESIZE", Cursor::Value::NE_RESIZE},
            {"N_RESIZE", Cursor::Value::N_RESIZE},
            {"S_RESIZE", Cursor::Value::S_RESIZE},
            {"W_RESIZE", Cursor::Value::W_RESIZE},
            {"E_RESIZE", Cursor::Value::E_RESIZE},
            {"OPEN_HAND", Cursor::Value::OPEN_HAND},
            {"CLOSED_HAND", Cursor::Value::CLOSED_HAND},
            {"HAND", Cursor::Value::HAND},
            {"MOVE", Cursor::Value::MOVE},
            {"DISAPPEAR", Cursor::Value::DISAPPEAR},
            {"H_RESIZE", Cursor::Value::H_RESIZE},
            {"V_RESIZE", Cursor::Value::V_RESIZE},
            {"NONE", Cursor::Value::NONE},
        };
        std::shared_ptr<const Cursor::Picture> makePicture(ImageCursor::ImagePtr image, double x, double y)
        {
            auto result = std::make_shared<Cursor::Picture>();
            if (image && !image->isError())
            {
                result->hotspotX.set(std::clamp(x, 0.0, std::max(0.0, image->getWidth() - 1)));
                result->hotspotY.set(std::clamp(y, 0.0, std::max(0.0, image->getHeight() - 1)));
            }
            result->image.set(std::move(image));
            return result;
        }
    }

    ImageCursor::ImageCursor(ImagePtr image, double hotspotX, double hotspotY) : Cursor(makePicture(std::move(image), hotspotX, hotspotY)) {}

    Cursor Cursor::cursor(const std::string& identifier)
    {
        std::string name = identifier;
        std::ranges::transform(name, name.begin(), [](char c) { return c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c; });
        for (const auto& [known, value] : names)
            if (known == name)
                return Cursor(value);
        auto image = std::make_shared<image::Image>(identifier);
        if (image->isError())
            throw std::invalid_argument("Cursor.cursor: neither a name of a cursor nor an image: " + identifier);
        return ImageCursor(std::move(image));
    }

    std::string Cursor::toString() const
    {
        if (value_ == Value::Null)
            return "null";
        const auto* found = std::ranges::find(names, value_, &std::pair<std::string_view, Value>::second);
        return found != std::end(names) ? std::string(found->first) : "CUSTOM";
    }
}

namespace cnaui::css
{
    std::optional<scene::Cursor> StyleConverter<scene::Cursor>::convert(const CssValue& value, const Units&)
    {
        if (value.kind == CssValue::Kind::Url || value.kind == CssValue::Kind::String)
        {
            // The same image gives an equal cursor each time styles are applied.
            static std::map<std::string, scene::Cursor> loaded;
            const auto [at, isNew] = loaded.try_emplace(value.text);
            if (isNew)
                at->second = scene::ImageCursor(std::make_shared<scene::image::Image>(value.text));
            return at->second;
        }
        if (value.isIdentifier("null"))
            return scene::Cursor();
        for (const auto& [name, cursor] : scene::names)
        {
            std::string dashed(name);
            for (char& c : dashed)
                c = c == '_' ? '-' : static_cast<char>(c - 'A' + 'a');
            if (value.isIdentifier(dashed))
                return scene::Cursor(cursor);
        }
        return std::nullopt;
    }
}
