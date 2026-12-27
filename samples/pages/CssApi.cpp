// SPDX-License-Identifier: MIT
// javafx.css as a program reads it: a style sheet parsed into rules, selectors and declarations, the errors it has, and the
// style sheet put to use.
#include <format>

#include <CNAUI/css/CssParser.hpp>
#include <CNAUI/css/Declaration.hpp>
#include <CNAUI/css/Rule.hpp>
#include <CNAUI/css/SimpleSelector.hpp>
#include <CNAUI/css/Stylesheet.hpp>
#include <CNAUI/scene/control/TextArea.hpp>
#include <CNAUI/scene/layout/StackPane.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using control::Label;
using samples::button;
using samples::group;
using samples::row;

namespace
{
    /// Base64, for a data URI of a style sheet.
    std::string base64(std::string_view text)
    {
        static constexpr char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        std::string result;
        unsigned buffer = 0;
        int bits = 0;
        for (const unsigned char c : text)
        {
            buffer = (buffer << 8) | c;
            bits += 8;
            while (bits >= 6)
            {
                bits -= 6;
                result += alphabet[(buffer >> bits) & 63];
            }
        }
        if (bits > 0)
            result += alphabet[(buffer << (6 - bits)) & 63];
        while (result.size() % 4 != 0)
            result += '=';
        return result;
    }

    std::string describe(const css::Selector& selector)
    {
        std::string text;
        for (std::size_t i = 0; i < selector.compounds.size(); ++i)
        {
            const css::SimpleSelector& part = selector.compounds[i];
            if (i > 0)
                text += selector.child[i - 1] ? " > " : " ";
            text += part.getName();
            if (!part.getId().empty())
                text += "#" + part.getId();
            for (const auto& name : part.getStyleClasses())
                text += "." + name;
        }
        return text;
    }
}

CNAUI_SAMPLE("javafx.css", "CssParser",
             "A style sheet as a program reads it: the CssParser makes a Stylesheet of rules, each with its selectors (types, ids, style classes, "
             "children) and its declarations (a property, a parsed value, !important), and tells the errors it skipped. Edit the sheet, parse it, "
             "and put it to use on the box below.",
             [](samples::Context& context) -> NodePtr {
                 auto source = std::make_shared<control::TextArea>(".sample-box { -fx-background-color: #d0ebff; -fx-padding: 12; }\n"
                                                                   ".sample-box > .label { -fx-text-fill: #1864ab; -fx-font-size: 18px !important; }\n"
                                                                   "#special, .sample-box .label:hover { -fx-underline: true; }\n"
                                                                   ".broken { -fx-background-color: ; }\n");
                 source->setPrefRowCount(6);
                 auto preview = std::make_shared<layout::StackPane>(std::make_shared<Label>("a label in the box"));
                 preview->getStyleClass().add("sample-box");
                 auto parse = button("parse", [source, &context] {
                     const auto sheet = css::CssParser().parse(source->getText());
                     context.log(std::format("{} rules, {} errors", sheet->getRules().size(), sheet->getErrors().size()));
                     for (const css::Rule& rule : sheet->getRules())
                     {
                         std::string selectors;
                         for (const auto& selector : rule.getSelectors())
                             selectors += (selectors.empty() ? "" : ", ") + describe(selector);
                         context.log("rule " + selectors);
                         for (const css::Declaration& declaration : rule.getDeclarations())
                             context.log(std::format("    {}: {}{}", declaration.getProperty(), declaration.getParsedValue().toString(), declaration.isImportant() ? " !important" : ""));
                     }
                     for (const auto& error : sheet->getErrors())
                         context.log(std::format("error on line {}: {}", error.line, error.getMessage()));
                 });
                 auto apply = button("put it to use", [source, preview, &context] {
                     preview->getStylesheets().setAll(std::vector<std::string>{"data:text/css;base64," + base64(source->getText())});
                     context.log("the box has the style sheet");
                 });
                 auto value = button("parseValue(\"linear-gradient(to right, red, blue)\")", [&context] {
                     context.log("value: " + css::CssParser::parseValue("linear-gradient(to right, red, blue)").toString());
                 });
                 return std::make_shared<layout::VBox>(10, source, row({parse, apply, value}), preview);
             })
