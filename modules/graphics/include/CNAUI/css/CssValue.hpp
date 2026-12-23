// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "CNAUI/css/PseudoClass.hpp"

namespace cnaui::css
{
    /// Where a value came from, in ascending priority. A value set by the program (USER) wins over
    /// the built-in stylesheet but not over the stylesheets of the application.
    enum class StyleOrigin { USER_AGENT, USER, AUTHOR, INLINE };

    /// The value part of a declaration as a tree of tokens (JavaFX: ParsedValue).
    struct CssValue
    {
        enum class Kind
        {
            Identifier, ///< text
            String,     ///< text
            Url,        ///< text
            Number,     ///< number with unit in text ("" for none, "%" for percent)
            Hash,       ///< text without '#'
            Function,   ///< text is the name, items are the comma separated arguments
            List,       ///< items separated by blanks
            Layers,     ///< items separated by commas
            Slash       ///< '/'
        };
        Kind kind = Kind::Identifier;
        std::string text;
        double number = 0;
        std::vector<CssValue> items;

        [[nodiscard]] bool isIdentifier(std::string_view name) const { return kind == Kind::Identifier && text == name; }
        /// The comma separated parts; a value without commas is its own only part.
        [[nodiscard]] std::vector<const CssValue*> layers() const;
        /// The blank separated parts of this value.
        [[nodiscard]] std::vector<const CssValue*> parts() const;
        [[nodiscard]] std::string toString() const;
        friend bool operator==(const CssValue&, const CssValue&) = default;
    };

    /// Property names are compared as small numbers.
    using NameId = int;
    [[nodiscard]] NameId nameId(std::string_view name);
    [[nodiscard]] std::string_view nameOf(NameId id);
    /// The number of a name that is in use already, or -1.
    [[nodiscard]] NameId existingNameId(std::string_view name);

    struct Declaration
    {
        NameId property;
        CssValue value;
        bool important = false;
        [[nodiscard]] bool isImportant() const { return important; }
        [[nodiscard]] const CssValue& getParsedValue() const { return value; }
        [[nodiscard]] std::string_view getProperty() const { return nameOf(property); }
    };

    /// `Type#id.class:pseudo` without combinators.
    struct SimpleSelector
    {
        std::string type; ///< empty: any
        std::string id;
        std::vector<std::string> styleClasses;
        std::vector<int> pseudoClasses;
        /// "*" for any.
        [[nodiscard]] std::string getName() const { return type.empty() ? "*" : type; }
        [[nodiscard]] const std::string& getId() const { return id; }
        [[nodiscard]] const std::vector<std::string>& getStyleClasses() const { return styleClasses; }
    };

    /// Simple selectors joined by descendant (blank) or child (>) combinators.
    struct Selector
    {
        std::vector<SimpleSelector> compounds; ///< from left to right
        std::vector<bool> child;               ///< child[i]: compounds[i + 1] is a direct child of compounds[i]
        int specificity = 0;
    };

    struct Rule
    {
        std::vector<Selector> selectors;
        std::vector<Declaration> declarations;
        [[nodiscard]] const std::vector<Selector>& getSelectors() const { return selectors; }
        [[nodiscard]] const std::vector<Declaration>& getDeclarations() const { return declarations; }
    };

    struct ParseError
    {
        int line;
        std::string message;
        [[nodiscard]] const std::string& getMessage() const { return message; }
    };

    /// A parsed style sheet.
    class Stylesheet
    {
    public:
        [[nodiscard]] const std::vector<Rule>& getRules() const { return rules_; }
        [[nodiscard]] const std::vector<ParseError>& getErrors() const { return errors_; }
        /// Fonts named by `@font-face { src: url(...) }`.
        [[nodiscard]] const std::vector<std::string>& fontSources() const { return fonts_; }
        /// Style sheets named by `@import`.
        [[nodiscard]] const std::vector<std::string>& imports() const { return imports_; }

    private:
        friend class CssParser;
        std::vector<Rule> rules_;
        std::vector<ParseError> errors_;
        std::vector<std::string> fonts_, imports_;
    };

    /// Reads CSS text. Like a browser it never fails: a declaration or rule it does not understand
    /// is reported in Stylesheet::getErrors() and skipped.
    class CssParser
    {
    public:
        [[nodiscard]] std::shared_ptr<const Stylesheet> parse(std::string_view text) const;
        /// Parses a style sheet that lies at @p docbase (a path or a file: URL). As in JavaFX, a relative url() of a
        /// declaration then names a file next to the style sheet: `url("../img/a.png")` in `/app/css/a.css` becomes
        /// `/app/img/a.png`. An address with a scheme or a leading '/' is kept as it is.
        [[nodiscard]] std::shared_ptr<const Stylesheet> parse(std::string_view docbase, std::string_view text) const;
        /// Parses the declarations of Node::setStyle(); they become one rule without selectors.
        [[nodiscard]] std::shared_ptr<const Stylesheet> parseInlineStyle(std::string_view text) const;
        /// Parses a single value. Throws std::invalid_argument when that is not possible.
        [[nodiscard]] static CssValue parseValue(std::string_view text);
    };
}
