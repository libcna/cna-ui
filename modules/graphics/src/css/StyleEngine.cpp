// SPDX-License-Identifier: MIT
#include "StyleEngine.hpp"

#include "CNAUI/scene/SubScene.hpp"

#include "CNAUI/detail/UserAgentStyles.hpp"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <tuple>

#include "CNAUI/scene/Parent.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/stage/Window.hpp"

namespace cnaui::detail
{
    using css::CssValue;
    using css::StyleOrigin;
    using scene::Node;
    using scene::Parent;
    using scene::text::Font;
    using scene::text::FontPosture;
    using scene::text::FontWeight;

    const StyleMap::Entry* StyleMap::find(css::NameId property) const
    {
        const auto it = std::ranges::lower_bound(entries, property, {}, &Entry::property);
        return it != entries.end() && it->property == property ? &*it : nullptr;
    }

    namespace
    {
        struct FontNames
        {
            explicit FontNames(const std::string& name)
                : font(css::nameId(name)), family(css::nameId(name + "-family")), size(css::nameId(name + "-size")), weight(css::nameId(name + "-weight")), style(css::nameId(name + "-style"))
            {
            }
            css::NameId font, family, size, weight, style;
        };
        const FontNames& fontNames()
        {
            static const FontNames names("-fx-font");
            return names;
        }

        SheetPtr index(std::shared_ptr<const css::Stylesheet> sheet, StyleOrigin origin)
        {
            auto result = std::make_shared<IndexedSheet>();
            result->origin = origin;
            const auto& rules = sheet->getRules();
            for (std::size_t i = 0; i < rules.size(); ++i)
                for (const auto& selector : rules[i].selectors)
                {
                    const auto& last = selector.compounds.back();
                    const IndexedSheet::Candidate candidate{static_cast<int>(i), &selector};
                    if (!last.id.empty())
                        result->byId[last.id].push_back(candidate);
                    else if (!last.styleClasses.empty())
                        result->byClass[last.styleClasses.front()].push_back(candidate);
                    else if (!last.type.empty())
                        result->byType[last.type].push_back(candidate);
                    else
                        result->universal.push_back(candidate);
                    for (std::size_t k = 0; k + 1 < selector.compounds.size(); ++k)
                        result->deepPseudoClasses.insert(selector.compounds[k].pseudoClasses.begin(), selector.compounds[k].pseudoClasses.end());
                    if (!last.pseudoClasses.empty())
                    {
                        // Descendants may look up or inherit what is declared here.
                        const auto& names = fontNames();
                        const bool passedOn = std::ranges::any_of(rules[i].declarations, [&](const css::Declaration& d) {
                            const auto name = d.getProperty();
                            static constexpr std::string_view own[] = {"-fx-background", "-fx-border", "-fx-text-fill", "-fx-effect", "-fx-opacity", "-fx-padding",
                                                                       "-fx-translate", "-fx-scale", "-fx-rotate", "-fx-graphic", "-fx-underline", "-fx-fill", "-fx-stroke"};
                            if (d.property == names.font || d.property == names.family || d.property == names.size || d.property == names.weight || d.property == names.style)
                                return true;
                            return name != "-fx-background" && std::ranges::none_of(own, [&](std::string_view prefix) { return name.starts_with(prefix); });
                        });
                        if (passedOn)
                            result->deepPseudoClasses.insert(last.pseudoClasses.begin(), last.pseudoClasses.end());
                    }
                }
            result->sheet = std::move(sheet);
            return result;
        }

        std::string percentDecoded(std::string_view text)
        {
            std::string result;
            for (std::size_t i = 0; i < text.size(); ++i)
            {
                const auto digit = [&](std::size_t at) {
                    const char c = at < text.size() ? text[at] : 'x';
                    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
                };
                if (text[i] == '%' && digit(i + 1) >= 0 && digit(i + 2) >= 0)
                {
                    result += static_cast<char>(digit(i + 1) * 16 + digit(i + 2));
                    i += 2;
                }
                else
                    result += text[i];
            }
            return result;
        }

        /// The bytes of base64 text; characters outside the alphabet, such as line breaks, are skipped.
        std::string base64Decoded(std::string_view text)
        {
            std::string result;
            unsigned buffer = 0;
            int bits = 0;
            for (const char c : text)
            {
                const int value = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' || c == '-' ? 62 : c == '/' || c == '_' ? 63 : -1;
                if (value < 0)
                    continue;
                buffer = (buffer << 6) | static_cast<unsigned>(value);
                bits += 6;
                if (bits >= 8)
                {
                    bits -= 8;
                    result += static_cast<char>((buffer >> bits) & 255);
                }
            }
            return result;
        }

        /// The text of a data URI, data:[<media type>][;charset=...][;base64],<data>, as JavaFX 21 takes any of them as a
        /// style sheet (tools/javafx-probes/DataUriLab).
        std::string dataText(std::string_view source)
        {
            const auto comma = source.find(',');
            if (comma == std::string_view::npos)
                return {};
            const std::string_view header = source.substr(5, comma - 5);
            const std::string data = percentDecoded(source.substr(comma + 1));
            return header.ends_with(";base64") ? base64Decoded(data) : data;
        }

        /// Loads a style sheet once for all scenes. Problems are reported on stderr, as JavaFX does.
        void load(const std::string& source, StyleOrigin origin, std::vector<SheetPtr>& into, int depth = 0)
        {
            static std::map<std::pair<std::string, StyleOrigin>, SheetPtr> loaded;
            SheetPtr sheet;
            std::string path = source;
            const bool data = source.starts_with("data:");
            if (path.starts_with("file://"))
                path.erase(0, 7);
            else if (path.starts_with("file:"))
                path.erase(0, 5);
            if (const auto it = loaded.find({source, origin}); it != loaded.end())
                sheet = it->second;
            else
            {
                std::string text;
                if (data)
                    text = dataText(source);
                else
                {
                    std::ifstream file(path, std::ios::binary);
                    if (!file)
                    {
                        std::fprintf(stderr, "CNAUI CSS: resource \"%s\" not found.\n", source.c_str());
                        return;
                    }
                    text.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
                }
                const auto parsed = data ? css::CssParser().parse(text) : css::CssParser().parse(path, text);
                for (const auto& error : parsed->getErrors())
                    std::fprintf(stderr, "CNAUI CSS: %s:%d: %s\n", data ? "data" : path.c_str(), error.line, error.message.c_str());
                const auto directory = path.substr(0, path.find_last_of('/') + 1);
                for (const auto& font : parsed->fontSources())
                    try
                    {
                        (void)Font::loadFont(font.starts_with('/') || data ? font : directory + font, 12);
                    }
                    catch (const std::exception& error)
                    {
                        std::fprintf(stderr, "CNAUI CSS: %s\n", error.what());
                    }
                sheet = index(parsed, origin);
                loaded[{source, origin}] = sheet;
            }
            if (depth < 8)
                for (const auto& import : sheet->sheet->imports())
                    load(import.starts_with('/') || import.starts_with("data:") || data ? import : path.substr(0, path.find_last_of('/') + 1) + import, origin, into, depth + 1);
            into.push_back(sheet);
        }

        std::vector<SheetPtr>& userAgentSheets()
        {
            static std::vector<SheetPtr> sheets;
            return sheets;
        }

        /// The sheet instead of them, and how often it was changed.
        struct Replacement
        {
            std::string source;
            std::size_t revision = 0;
        };
        Replacement& replacement()
        {
            static Replacement value;
            return value;
        }
        bool isBuiltIn(const std::string& source) { return source.empty() || source == "MODENA" || source == "CASPIAN"; }

        bool matchesCompound(const css::SimpleSelector& s, const Node& node)
        {
            if (!s.type.empty() && s.type != node.getTypeSelector())
                return false;
            if (!s.id.empty() && s.id != node.getId())
                return false;
            const auto& classes = node.getStyleClass().asVector();
            for (const auto& name : s.styleClasses)
                if (std::ranges::find(classes, name) == classes.end())
                    return false;
            const auto& states = node.pseudoClassStates();
            static const int leftToRight = css::PseudoClass::getPseudoClass("dir(ltr)").id(), rightToLeft = css::PseudoClass::getPseudoClass("dir(rtl)").id();
            return std::ranges::all_of(s.pseudoClasses, [&](int id) { return id == leftToRight ? !std::ranges::binary_search(states, rightToLeft) : std::ranges::binary_search(states, id); });
        }

        bool matchesFrom(const css::Selector& selector, std::size_t at, const Node& node)
        {
            if (!matchesCompound(selector.compounds[at], node))
                return false;
            if (at == 0)
                return true;
            for (const Node* outer = node.getParent(); outer != nullptr; outer = outer->getParent())
            {
                if (matchesFrom(selector, at - 1, *outer))
                    return true;
                if (selector.child[at - 1])
                    return false;
            }
            return false;
        }
    }

    bool StyleEngine::matches(const css::Selector& selector, const Node& node) { return matchesFrom(selector, selector.compounds.size() - 1, node); }

    void StyleEngine::addUserAgentStylesheet(std::string_view text)
    {
        const auto sheet = css::CssParser().parse(text);
        for (const auto& error : sheet->getErrors())
            std::fprintf(stderr, "CNAUI CSS: user agent stylesheet:%d: %s\n", error.line, error.message.c_str());
        userAgentSheets().push_back(index(sheet, StyleOrigin::USER_AGENT));
    }

    const std::vector<SheetPtr>& StyleEngine::sceneSheets()
    {
        if (!sheetsValid_ || userAgentCount_ != userAgentSheets().size() || userAgentRevision_ != replacement().revision)
        {
            const std::string& base = isBuiltIn(scene_.getUserAgentStylesheet()) ? replacement().source : scene_.getUserAgentStylesheet();
            sheets_.clear();
            if (isBuiltIn(base))
                sheets_ = userAgentSheets();
            else
                load(base, StyleOrigin::USER_AGENT, sheets_);
            userAgentCount_ = userAgentSheets().size();
            userAgentRevision_ = replacement().revision;
            for (const auto& source : scene_.getStylesheets())
                load(source, StyleOrigin::AUTHOR, sheets_);
            sheetsValid_ = true;
            cache_.clear();
        }
        return sheets_;
    }

    void StyleEngine::sheetsChanged()
    {
        sheetsValid_ = false;
        cache_.clear();
    }

    bool StyleEngine::affectsDescendants(css::PseudoClass pseudoClass)
    {
        // Sheets of single parents are not indexed here; they are rare enough to be pessimistic.
        for (const auto& sheet : sceneSheets())
            if (sheet->deepPseudoClasses.contains(pseudoClass.id()))
                return true;
        return parentSheets_;
    }

    std::vector<SheetPtr> StyleEngine::sheetsFor(const Node& node)
    {
        std::vector<SheetPtr> result = sceneSheets();
        std::vector<const Parent*> parents;
        for (const Node* at = &node; at != nullptr; at = at->getParent())
            if (const auto* parent = dynamic_cast<const Parent*>(at); parent != nullptr && (!parent->getStylesheets().isEmpty() || !parent->getUserAgentStylesheet().empty()))
                parents.push_back(parent);
        for (const Parent* parent : parents)
            if (const auto own = parent->getUserAgentStylesheet(); !own.empty())
                load(own, StyleOrigin::USER_AGENT, result);
        for (auto it = parents.rbegin(); it != parents.rend(); ++it)
            for (const auto& source : (*it)->getStylesheets())
                load(source, StyleOrigin::AUTHOR, result);
        return result;
    }

    /// The sub scene that @p node is in, the nearest if they nest; null for a node of the scene itself.
    const scene::SubScene* StyleEngine::subSceneOf(const Node& node)
    {
        const Node* top = &node;
        while (top->getParent() != nullptr)
            top = top->getParent();
        const auto* root = dynamic_cast<const Parent*>(top);
        return root != nullptr ? dynamic_cast<const scene::SubScene*>(root->getSubSceneHost()) : nullptr;
    }

    std::vector<SheetPtr> StyleEngine::sheetsInside(const Node& node, const scene::SubScene& host)
    {
        // As in JavaFX 21 (SubSceneStyleLab): the sub scene's user agent sheet, or else the application's, not the scene's;
        // then the scene's own sheets and those of the parents.
        std::vector<SheetPtr> result;
        const std::string& own = host.getUserAgentStylesheet();
        const std::string& application = replacement().source;
        if (!own.empty())
            load(own, StyleOrigin::USER_AGENT, result);
        else if (isBuiltIn(application))
            result = userAgentSheets();
        else
            load(application, StyleOrigin::USER_AGENT, result);
        for (const auto& source : scene_.getStylesheets())
            load(source, StyleOrigin::AUTHOR, result);
        std::vector<const Parent*> parents;
        for (const Node* at = &node; at != nullptr; at = at->getParent())
            if (const auto* parent = dynamic_cast<const Parent*>(at); parent != nullptr && (!parent->getStylesheets().isEmpty() || !parent->getUserAgentStylesheet().empty()))
                parents.push_back(parent);
        for (const Parent* parent : parents)
            if (const auto kind = parent->getUserAgentStylesheet(); !kind.empty())
                load(kind, StyleOrigin::USER_AGENT, result);
        for (auto it = parents.rbegin(); it != parents.rend(); ++it)
            for (const auto& source : (*it)->getStylesheets())
                load(source, StyleOrigin::AUTHOR, result);
        return result;
    }

    std::shared_ptr<const StyleMap> StyleEngine::matched(const Node& node)
    {
        struct Match
        {
            const css::Rule* rule;
            StyleOrigin origin;
            int specificity, sheet, index;
        };
        std::vector<Match> matches;
        std::vector<SheetPtr> all;
        const std::vector<SheetPtr>* sheets = &sceneSheets();
        if (const auto* host = subSceneOf(node))
        {
            all = sheetsInside(node, *host);
            sheets = &all;
        }
        else if (parentSheets_)
        {
            all = sheetsFor(node);
            sheets = &all;
        }
        for (std::size_t s = 0; s < sheets->size(); ++s)
        {
            const auto& sheet = *(*sheets)[s];
            const auto collect = [&](const std::vector<IndexedSheet::Candidate>& candidates) {
                for (const auto& [rule, selector] : candidates)
                    if (StyleEngine::matches(*selector, node))
                        matches.push_back({&sheet.sheet->getRules()[static_cast<std::size_t>(rule)], sheet.origin, selector->specificity, static_cast<int>(s), rule});
            };
            const auto lookUp = [&](const auto& map, const std::string& key) {
                if (const auto it = map.find(key); it != map.end())
                    collect(it->second);
            };
            if (!node.getId().empty())
                lookUp(sheet.byId, node.getId());
            for (const auto& name : node.getStyleClass())
                lookUp(sheet.byClass, name);
            lookUp(sheet.byType, std::string(node.getTypeSelector()));
            collect(sheet.universal);
        }
        std::ranges::sort(matches, {}, [](const Match& m) { return std::tuple(m.origin, m.specificity, m.sheet, m.index); });
        if (node.inlineSheet_)
            matches.push_back({&node.inlineSheet_->getRules().front(), StyleOrigin::INLINE, 0, 0, 0});

        std::vector<const void*> key;
        for (const auto& match : matches)
            key.push_back(match.rule);
        if (!node.inlineSheet_)
            if (const auto it = cache_.find(key); it != cache_.end())
                return it->second;

        auto map = std::make_shared<StyleMap>();
        if (node.inlineSheet_)
            map->sheets.push_back(node.inlineSheet_);
        for (const auto& sheet : *sheets)
            map->sheets.push_back(sheet->sheet);
        for (const bool important : {false, true})
            for (const auto& match : matches)
                for (const auto& declaration : match.rule->declarations)
                {
                    if (declaration.important != important)
                        continue;
                    const auto at = std::ranges::lower_bound(map->entries, declaration.property, {}, &StyleMap::Entry::property);
                    const StyleMap::Entry entry{declaration.property, &declaration.value, match.origin};
                    if (at != map->entries.end() && at->property == declaration.property)
                        *at = entry;
                    else
                        map->entries.insert(at, entry);
                }
        if (!node.inlineSheet_)
            cache_[key] = map;
        return map;
    }

    namespace
    {
        /// What the properties of one node see.
        class NodeStyles final : public css::StyleLookup
        {
        public:
            using Find = const StyleMap::Entry* (*)(const Node&, css::NameId);
            NodeStyles(const Node& node, Find own) : node_(node), own_(own) {}

            [[nodiscard]] std::optional<Found> find(css::NameId property, bool inherits) const override
            {
                const Node* at = &node_;
                const StyleMap::Entry* entry = own_(*at, property);
                while (entry == nullptr ? inherits : entry->value->isIdentifier("inherit"))
                {
                    inherits = true;
                    at = at->getParent();
                    if (at == nullptr)
                        return std::nullopt;
                    entry = own_(*at, property);
                }
                if (entry == nullptr)
                    return std::nullopt;
                return Found{resolve(*entry->value, *at, 0), entry->origin};
            }
            [[nodiscard]] const css::Units& units() const override { return units_; }
            [[nodiscard]] std::optional<std::pair<Font, StyleOrigin>> font() const override { return font_; }

            /// Replaces identifiers that name another declaration, such as -fx-base.
            [[nodiscard]] CssValue resolve(const CssValue& value, const Node& from, int depth) const
            {
                if (depth > 24)
                    return value;
                if (value.kind == CssValue::Kind::Identifier)
                {
                    if (const auto name = css::existingNameId(value.text); name >= 0)
                        for (const Node* at = &from; at != nullptr; at = at->getParent())
                            if (const auto* entry = own_(*at, name); entry != nullptr && !(entry->value->isIdentifier(value.text)))
                                return resolve(*entry->value, at == &from ? from : node_, depth + 1);
                    return value;
                }
                if (value.items.empty())
                    return value;
                CssValue result = value;
                for (auto& item : result.items)
                    item = resolve(item, from, depth + 1);
                return result;
            }

            css::Units units_;
            std::optional<std::pair<Font, StyleOrigin>> font_;

        private:
            const Node& node_;
            Find own_;
        };

        std::optional<FontWeight> toWeight(const CssValue& value)
        {
            static constexpr std::pair<std::string_view, FontWeight> names[] = {{"normal", FontWeight::NORMAL}, {"bold", FontWeight::BOLD}, {"bolder", FontWeight::BOLD},
                                                                                {"lighter", FontWeight::LIGHT}};
            if (value.kind == CssValue::Kind::Number && value.text.empty() && value.number >= 100 && value.number <= 900)
                return FontWeight::findByWeight(static_cast<int>(value.number / 100) * 100);
            return css::toEnum<FontWeight>(value, names);
        }

        /// Reads a font property and its four parts.
        /// @param declaration returns what is declared for a name, if anything.
        /// @return the font and the strongest origin, or nothing without a declaration.
        template <typename Declaration>
        std::optional<std::pair<Font, StyleOrigin>> fontFrom(const FontNames& names, const Font& base, const css::Units& units, Declaration declaration)
        {
            std::string family = base.getFamily();
            FontWeight weight = base.getWeight();
            FontPosture posture = base.getPosture();
            double size = base.getSize();
            std::optional<StyleOrigin> whole, declared;
            // A part does not count against the whole font from a stronger style sheet.
            const auto read = [&](css::NameId name) -> std::optional<CssValue> {
                const std::optional<css::StyleLookup::Found> found = declaration(name);
                if (!found || (whole && found->origin < *whole))
                    return std::nullopt;
                if (name == names.font)
                    whole = found->origin;
                declared = declared ? std::max(*declared, found->origin) : found->origin;
                return found->value;
            };
            const auto readSize = [&](const CssValue& value) {
                bool percent = false;
                if (const auto s = css::toSize(value, units, &percent))
                    size = percent ? *s * base.getSize() : *s;
            };
            if (const auto value = read(names.font))
            {
                // [[ <style> || <weight> ]? <size> <family> ]
                weight = FontWeight::NORMAL;
                posture = FontPosture::REGULAR;
                for (const auto* part : value->layers().front()->parts())
                    if (part->isIdentifier("normal"))
                        continue;
                    else if (part->kind == CssValue::Kind::Number && !toWeight(*part))
                        readSize(*part);
                    else if (const auto w = toWeight(*part))
                        weight = *w;
                    else if (const auto p = css::StyleConverter<FontPosture>::convert(*part, units))
                        posture = *p;
                    else if (part->kind == CssValue::Kind::String || part->kind == CssValue::Kind::Identifier)
                        family = part->text;
            }
            if (const auto value = read(names.family))
            {
                const auto* first = value->layers().front();
                family = first->kind == CssValue::Kind::List ? first->toString() : first->text;
            }
            if (const auto value = read(names.size))
                readSize(*value);
            if (const auto value = read(names.weight))
                weight = toWeight(*value).value_or(weight);
            if (const auto value = read(names.style))
                posture = css::StyleConverter<FontPosture>::convert(*value, units).value_or(posture);
            return declared ? std::optional(std::pair(Font::font(family, weight, posture, size), *declared)) : std::nullopt;
        }
    }

    void StyleEngine::style(Node& node)
    {
        node.styles_ = matched(node);
        NodeStyles styles(node, [](const Node& n, css::NameId property) { return n.styles_ ? n.styles_->find(property) : nullptr; });

        // The font comes first, because other lengths may be relative to it.
        const Node* parent = node.getParent();
        std::optional<std::pair<Font, StyleOrigin>> inherited = parent != nullptr ? parent->cssFont_ : std::nullopt;
        if (inherited && inherited->second == StyleOrigin::USER)
            inherited->second = StyleOrigin::USER_AGENT;
        const Font base = inherited ? inherited->first : Font();
        styles.units_.fontSize = base.getSize();
        styles.font_ = fontFrom(fontNames(), base, styles.units_, [&](css::NameId name) -> std::optional<css::StyleLookup::Found> {
            const auto* entry = node.styles_->find(name);
            if (entry == nullptr || entry->value->isIdentifier("inherit"))
                return std::nullopt;
            return css::StyleLookup::Found{styles.resolve(*entry->value, node, 0), entry->origin};
        });
        if (!styles.font_)
            styles.font_ = inherited;
        else if (inherited)
            styles.font_->second = std::max(styles.font_->second, inherited->second);

        node.cssFont_ = styles.font_;
        for (auto* property : node.styleableProperties())
            if (property->cssName() == fontNames().font && property->getStyleOrigin() == StyleOrigin::USER && (!styles.font_ || styles.font_->second == StyleOrigin::USER_AGENT))
                if (const auto* font = dynamic_cast<const css::StyleableProperty<Font>*>(property))
                    node.cssFont_ = std::pair(font->getValue(), StyleOrigin::USER);
        if (node.cssFont_)
            styles.units_.fontSize = node.cssFont_->first.getSize();

        node.applyingCss_ = true;
        try
        {
            for (auto* property : node.styleableProperties())
                property->applyStyle(styles);
        }
        catch (...)
        {
            node.applyingCss_ = false;
            throw;
        }
        node.applyingCss_ = false;
    }

    void StyleEngine::visit(Node& node, bool force)
    {
        const bool self = force || node.cssDirty_, below = self ? force || node.cssDeep_ : false;
        const bool some = node.cssDirtyBelow_;
        node.cssDirty_ = node.cssDirtyBelow_ = false;
        node.cssDeep_ = false;
        if (self)
            style(node);
        if (below || some || node.cssDirtyBelow_) // skins may be created while styling
        {
            node.cssDirtyBelow_ = false;
            for (const auto& child : std::vector<scene::NodePtr>(node.childNodes()))
                visit(*child, below);
        }
    }

    void StyleEngine::applyPending()
    {
        const auto root = scene_.getRoot();
        if (root && userAgentRevision_ != replacement().revision)
        {
            (void)sceneSheets();
            root->reapplyCss();
        }
        if (!root || (!root->cssDirty_ && !root->cssDirtyBelow_))
            return;
        parentSheets_ = scene_.hasParentStylesheets();
        visit(*root, false);
    }

    void StyleEngine::apply(Node& node)
    {
        parentSheets_ = scene_.hasParentStylesheets();
        Node* top = &node;
        for (scene::Parent* outer = node.getParent(); outer != nullptr; outer = outer->getParent())
            if (outer->cssDirty_)
                top = outer;
        visit(*top, true);
    }
}

void cnaui::detail::addUserAgentStylesheet(std::string_view text) { StyleEngine::addUserAgentStylesheet(text); }
void cnaui::detail::setUserAgentStylesheet(const std::string& source)
{
    auto& current = replacement();
    if (current.source == source)
        return;
    current.source = source;
    ++current.revision;
    for (stage::Window* window : stage::Window::getWindows())
        if (window->getScene())
            window->getScene()->requestFrame();
}
const std::string& cnaui::detail::getUserAgentStylesheet() { return replacement().source; }

namespace cnaui::css
{
    std::optional<std::pair<scene::text::Font, StyleOrigin>> readFontNamed(const StyleLookup& styles, const std::string& property)
    {
        const auto inherited = styles.font();
        const scene::text::Font base = inherited ? inherited->first : scene::text::Font();
        return detail::fontFrom(detail::FontNames(property), base, styles.units(), [&](NameId name) { return styles.find(name, false); });
    }
}
