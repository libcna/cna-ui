// SPDX-License-Identifier: MIT
// The formats of data, what a content tells and what the clipboard gives back, as measured in JavaFX 21 with
// tools/javafx-probes/ClipboardLab.java. The values of JavaFX stand in the comments and the expectations.
#include "UiFixture.hpp"

#include <format>

#include "CNAUI/detail/ClipboardExchange.hpp"
#include "CNAUI/scene/image/PixelWriter.hpp"
#include "CNAUI/scene/image/WritableImage.hpp"
#include "CNAUI/scene/input/Clipboard.hpp"
#include "CNAUI/scene/layout/Pane.hpp"

using namespace cnaui::scene::input;

class ClipboardLikeJavaFX : public cnaui::test::UiTest
{
protected:
    static std::string types(const std::set<DataFormat>& all)
    {
        std::set<std::string> names;
        for (const auto& format : all)
            names.insert(format.toString());
        std::string text = "[";
        for (const auto& name : names)
            text += (text.size() > 1 ? ", " : "") + name;
        return text + "]";
    }
};

TEST_F(ClipboardLikeJavaFX, Formats)
{
    EXPECT_EQ(DataFormat::PLAIN_TEXT.toString(), "[text/plain]");
    EXPECT_EQ(DataFormat::HTML.toString(), "[text/html]");
    EXPECT_EQ(DataFormat::RTF.toString(), "[text/rtf]");
    EXPECT_EQ(DataFormat::URL.toString(), "[text/uri-list]");
    EXPECT_EQ(DataFormat::IMAGE.toString(), "[application/x-java-rawimage]");
    EXPECT_EQ(DataFormat::FILES.toString(), "[application/x-java-file-list, java.file-list]");
    const DataFormat own("application/x-own", "own-kind");
    EXPECT_EQ(own.toString(), "[application/x-own, own-kind]");
    EXPECT_EQ(DataFormat::lookupMimeType("own-kind"), own);
    EXPECT_EQ(DataFormat::lookupMimeType("application/x-own"), own);
    EXPECT_EQ(DataFormat::lookupMimeType("text/plain"), DataFormat::PLAIN_TEXT);
    EXPECT_EQ(DataFormat::lookupMimeType("text/html"), DataFormat::HTML);
    EXPECT_FALSE(DataFormat::lookupMimeType("nothing/such"));
    EXPECT_NE(DataFormat::PLAIN_TEXT, DataFormat::HTML);
    // Different on purpose: a format may be made again here, JavaFX throws an IllegalArgumentException.
    EXPECT_EQ(DataFormat("application/x-own", "own-kind"), own);
}

TEST_F(ClipboardLikeJavaFX, Content)
{
    ClipboardContent c;
    EXPECT_EQ(c.size(), 0);
    EXPECT_TRUE(c.isEmpty());
    EXPECT_FALSE(c.hasString() || c.hasUrl() || c.hasHtml() || c.hasRtf() || c.hasImage() || c.hasFiles());
    EXPECT_EQ(c.getString(), ""); // JavaFX tells null
    EXPECT_EQ(c.getImage(), nullptr);
    c.putString("text").putUrl("http://example.org/").putHtml("<b>x</b>").putRtf("{\\rtf1 x}").putFiles({"/tmp/a.txt"}).putFilesByPath({"/tmp/b.txt", "/tmp/c.txt"});
    c.putImage(std::make_shared<cnaui::scene::image::WritableImage>(2, 2));
    EXPECT_EQ(c.size(), 6);
    EXPECT_EQ(c.getString(), "text");
    EXPECT_EQ(c.getUrl(), "http://example.org/");
    EXPECT_EQ(c.getHtml(), "<b>x</b>");
    EXPECT_EQ(c.getRtf(), "{\\rtf1 x}");
    ASSERT_EQ(c.getFiles().size(), 2U); // the files that were put last
    EXPECT_EQ(c.getFiles()[0], "/tmp/b.txt");
    EXPECT_TRUE(c.getImage());
    EXPECT_EQ(types(c.keySet()), "[[application/x-java-file-list, java.file-list], [application/x-java-rawimage], [text/html], [text/plain], [text/rtf], [text/uri-list]]");
    c.putString("");
    EXPECT_TRUE(c.hasString());
    EXPECT_EQ(c.getString(), "");
    EXPECT_TRUE(c.remove(DataFormat::PLAIN_TEXT).has_value());
    EXPECT_FALSE(c.hasString());
    EXPECT_EQ(c.size(), 5);
    const DataFormat own("application/x-own", "own-kind");
    c.put(own, std::string("mine"));
    EXPECT_TRUE(c.containsKey(own));
    EXPECT_EQ(std::any_cast<std::string>(c.get(own)), "mine");
    EXPECT_FALSE(c.get(DataFormat::PLAIN_TEXT).has_value());
    // A value of another kind is there, but it is not a text: JavaFX throws a ClassCastException when it is asked for.
    ClipboardContent wrong;
    wrong.put(DataFormat::PLAIN_TEXT, 42);
    EXPECT_TRUE(wrong.hasString());
    EXPECT_EQ(wrong.getString(), "");
    c.clear();
    EXPECT_TRUE(c.isEmpty());
}

TEST_F(ClipboardLikeJavaFX, TheClipboard)
{
    show(std::make_shared<cnaui::scene::layout::Pane>());
    auto& board = Clipboard::getSystemClipboard();
    EXPECT_EQ(&Clipboard::getSystemClipboard(), &board);
    ClipboardContent one;
    one.putString("first").putHtml("<i>first</i>");
    EXPECT_TRUE(board.setContent(one));
    EXPECT_TRUE(board.hasString());
    EXPECT_EQ(board.getString(), "first");
    EXPECT_TRUE(board.hasHtml());
    EXPECT_EQ(board.getHtml(), "<i>first</i>");
    EXPECT_FALSE(board.hasUrl() || board.hasRtf() || board.hasImage() || board.hasFiles());
    EXPECT_TRUE(board.getFiles().empty());
    EXPECT_EQ(std::any_cast<std::string>(board.getContent(DataFormat::PLAIN_TEXT)), "first");
    EXPECT_FALSE(board.getContent(DataFormat::URL).has_value());
    EXPECT_FALSE(board.hasContent(DataFormat::URL));
    const DataFormat own("application/x-own", "own-kind");
    ClipboardContent two;
    two.putUrl("http://example.org/a").put(own, std::string("mine"));
    EXPECT_TRUE(board.setContent(two)); // which replaces everything
    EXPECT_FALSE(board.hasString());
    EXPECT_FALSE(board.hasHtml());
    EXPECT_EQ(board.getUrl(), "http://example.org/a");
    EXPECT_EQ(std::any_cast<std::string>(board.getContent(own)), "mine");
    EXPECT_EQ(types(board.getContentTypes()), "[[application/x-own, own-kind], [text/uri-list]]");
    // The clipboard has a copy: what the content gets later is not on it.
    one.putString("changed later");
    EXPECT_TRUE(board.setContent(one));
    one.putString("after");
    EXPECT_EQ(board.getString(), "changed later");
    // An empty content clears the clipboard and tells false.
    EXPECT_FALSE(board.setContent(ClipboardContent()));
    EXPECT_FALSE(board.hasString() || board.hasHtml() || board.hasUrl());
    ClipboardContent files;
    files.putFiles({"/tmp/a.txt", "/tmp/b b.txt"});
    EXPECT_TRUE(board.setContent(files));
    EXPECT_TRUE(board.hasFiles());
    ASSERT_EQ(board.getFiles().size(), 2U);
    EXPECT_EQ(board.getFiles()[1], "/tmp/b b.txt");
    EXPECT_FALSE(board.hasString());
    board.setContent(one);
    board.clear();
    EXPECT_FALSE(board.hasString() || board.hasHtml() || board.hasFiles());
    EXPECT_TRUE(board.getContentTypes().empty());
}

// What the clipboard of the system offers to other applications and makes of what they offer, as JavaFX 21 does on
// X11 (tools/javafx-probes/ClipboardExchangeLab.java, clipboardexchange-fx.txt, with xclip as the other application).
namespace
{
    std::string offers(const ClipboardContent& content)
    {
        std::string text;
        for (const auto& type : cnaui::detail::mimeTypesOf(content))
            text += (text.empty() ? "" : ", ") + type;
        return text;
    }
    std::string data(const ClipboardContent& content, std::string_view type) { return cnaui::detail::dataOf(content, type).value_or("(none)"); }
    std::shared_ptr<cnaui::scene::image::WritableImage> picture()
    {
        auto image = std::make_shared<cnaui::scene::image::WritableImage>(3, 2);
        auto writer = image->getPixelWriter();
        writer->setColor(0, 0, cnaui::scene::paint::Color::RED);
        writer->setColor(1, 0, cnaui::scene::paint::Color::rgb(0, 255, 0, 0.5));
        writer->setColor(2, 0, cnaui::scene::paint::Color::BLUE);
        writer->setColor(0, 1, cnaui::scene::paint::Color::TRANSPARENT);
        writer->setColor(1, 1, cnaui::scene::paint::Color::WHITE);
        writer->setColor(2, 1, cnaui::scene::paint::Color::rgb(10, 20, 30));
        return image;
    }
    /// Another application that offers bytes in MIME types.
    struct Offering
    {
        std::vector<std::pair<std::string, std::string>> offered;
        std::vector<std::string> types() const
        {
            std::vector<std::string> all;
            for (const auto& [type, bytes] : offered)
                all.push_back(type);
            return all;
        }
        cnaui::detail::ClipboardFetch fetch() const
        {
            return [this](const std::string& type) -> std::optional<std::string> {
                for (const auto& [name, bytes] : offered)
                    if (name == type)
                        return bytes;
                return std::nullopt;
            };
        }
        std::string tell() const
        {
            const auto types = this->types();
            const auto formats = cnaui::detail::formatsOf(types, fetch());
            const auto value = [&](const DataFormat& format) { return cnaui::detail::valueOf(format, types, fetch()); };
            std::string text = "string " + std::string(formats.contains(DataFormat::PLAIN_TEXT) ? "true " + std::any_cast<std::string>(value(DataFormat::PLAIN_TEXT)) : "false ");
            text += "; html " + std::string(formats.contains(DataFormat::HTML) ? "true " + std::any_cast<std::string>(value(DataFormat::HTML)) : "false ");
            text += "; url " + std::string(formats.contains(DataFormat::URL) ? "true " + std::any_cast<std::string>(value(DataFormat::URL)) : "false ");
            text += "; image ";
            if (!formats.contains(DataFormat::IMAGE))
                text += "none";
            else if (const auto any = value(DataFormat::IMAGE); const auto* image = std::any_cast<ImagePtr>(&any))
                text += std::format("{}x{} {} {} {:08x}", (*image)->getWidth(), (*image)->getHeight(), (*image)->getColor(0, 0).toString(), (*image)->getColor(2, 1).toString(),
                                    (*image)->getPixelReader()->getArgb(1, 0));
            else
                text += "null";
            text += "; files " + std::string(formats.contains(DataFormat::FILES) ? "true [" : "false ");
            if (formats.contains(DataFormat::FILES))
            {
                std::string list;
                for (const auto& file : std::any_cast<Files>(value(DataFormat::FILES)))
                    list += (list.empty() ? "" : ", ") + file.string();
                text += list + "]";
            }
            return text;
        }
    };
}

TEST(ClipboardExchangeLikeJavaFX, WhatIsOfferedToOthers)
{
    EXPECT_EQ(offers(ClipboardContent().putString("héllo")), "text/plain;charset=utf-8, UTF8_STRING, text/plain, STRING, TEXT");
    EXPECT_EQ(data(ClipboardContent().putString("héllo"), "UTF8_STRING"), "héllo");
    EXPECT_EQ(offers(ClipboardContent().putImage(picture())), "image/png, image/bmp"); // JavaFX: all that GTK can write
    const Files files{"/D/a b.txt", "/D/ü.txt"};
    EXPECT_EQ(offers(ClipboardContent().putFiles(files)), "text/uri-list"); // no text
    EXPECT_EQ(data(ClipboardContent().putFiles(files), "text/uri-list"), "file:///D/a%20b.txt\r\nfile:///D/%C3%BC.txt\r\n");
    EXPECT_EQ(data(ClipboardContent().putFiles(files), "UTF8_STRING"), "(none)");
    EXPECT_EQ(offers(ClipboardContent().putHtml("<b>x</b>").putString("x")), "text/plain;charset=utf-8, UTF8_STRING, text/plain, STRING, TEXT, text/html");
    EXPECT_EQ(data(ClipboardContent().putHtml("<b>x</b>").putString("x"), "text/html"), "<b>x</b>");
    EXPECT_EQ(offers(ClipboardContent().putUrl("https://example.org/")), "text/uri-list");
    EXPECT_EQ(data(ClipboardContent().putUrl("https://example.org/"), "text/uri-list"), "https://example.org/\r\n");
    // JavaFX offers a format of the application's own as a serialized Java object; CNAUI keeps it in the process.
    EXPECT_EQ(offers(ClipboardContent().put(DataFormat("application/x-own"), std::string("mine")).putString("s")), "text/plain;charset=utf-8, UTF8_STRING, text/plain, STRING, TEXT");
    EXPECT_EQ(offers(ClipboardContent().putRtf("{\\rtf1 x}")), "text/rtf");
    EXPECT_EQ(data(ClipboardContent().putRtf("{\\rtf1 x}"), "text/rtf"), "{\\rtf1 x}");
    EXPECT_EQ(data(ClipboardContent().putFiles({"/D/x#%+(1) ~,;=@&$!'[a]:\\.txt", "/nowhere/missing.txt"}), "text/uri-list"),
              "file:///D/x%23%25+(1)%20~,%3B=@&$!'%5Ba%5D:%5C.txt\r\nfile:///nowhere/missing.txt\r\n");
    const auto all = ClipboardContent().putFiles({"/D/a b.txt"}).putUrl("https://example.org/u").putString("t");
    EXPECT_EQ(offers(all), "text/plain;charset=utf-8, UTF8_STRING, text/plain, STRING, TEXT, text/uri-list");
    EXPECT_EQ(data(all, "text/uri-list"), "file:///D/a%20b.txt\r\nhttps://example.org/u\r\n");
    EXPECT_EQ(offers(ClipboardContent()), "");
}

TEST(ClipboardExchangeLikeJavaFX, WhatIsMadeOfWhatOthersOffer)
{
    const auto tell = [](std::vector<std::pair<std::string, std::string>> offered) { return Offering{std::move(offered)}.tell(); };
    EXPECT_EQ(tell({{"UTF8_STRING", "ünïcode text"}}), "string true ünïcode text; html false ; url false ; image none; files false ");
    EXPECT_EQ(tell({{"text/html", "<i>h</i>"}}), "string false ; html true <i>h</i>; url false ; image none; files false ");
    EXPECT_EQ(tell({{"text/uri-list", "file:///D/a%20b.txt\r\nfile:///D/%C3%BC.txt\r\n"}}), "string false ; html false ; url false ; image none; files true [/D/a b.txt, /D/ü.txt]");
    // JavaFX fails with an exception inside: CNAUI leaves the comment out and takes the files and the web address.
    EXPECT_EQ(tell({{"text/uri-list", "# comment\r\nhttps://example.org/x\r\nfile:///D/a%20b.txt\r\n"}}),
              "string false ; html false ; url true https://example.org/x; image none; files true [/D/a b.txt]");
    EXPECT_EQ(tell({{"text/uri-list", "file://localhost/D/a%20b.txt\r\n"}}), "string false ; html false ; url false ; image none; files true [/D/a b.txt]");
    EXPECT_EQ(tell({{"x-special/gnome-copied-files", "copy\nfile:///D/a%20b.txt"}}), "string false ; html false ; url false ; image none; files false ");
    EXPECT_EQ(tell({{"text/uri-list", "https://example.org/x\r\n"}}), "string false ; html false ; url true https://example.org/x; image none; files false ");
    EXPECT_EQ(tell({{"text/rtf", "{\\rtf1 r}"}}), "string false ; html false ; url false ; image none; files false ");
    EXPECT_EQ(tell({{"text/uri-list", "file:///nowhere/missing.txt\r\n"}}), "string false ; html false ; url false ; image none; files true [/nowhere/missing.txt]");
    EXPECT_EQ(tell({{"UTF8_STRING", "file:///D/a%20b.txt"}}), "string true file:///D/a%20b.txt; html false ; url false ; image none; files false ");
    EXPECT_EQ(tell({{"text/uri-list", "file:///D/%C3%BC.txt"}}), "string false ; html false ; url false ; image none; files true [/D/ü.txt]");
    const auto rgba = cnaui::detail::rgbaOf(*picture());
    // JavaFX: image 3x2 0xff0000ff 0x0a141eff 8000ff00, from PNG and BMP alike
    EXPECT_EQ(tell({{"image/png", cnaui::detail::encodePng(3, 2, rgba)}}), "string false ; html false ; url false ; image 3x2 0xff0000ff 0x0a141eff 8000ff00; files false ");
    EXPECT_EQ(tell({{"image/bmp", cnaui::detail::encodeBmp(3, 2, rgba)}}), "string false ; html false ; url false ; image 3x2 0xff0000ff 0x0a141eff 8000ff00; files false ");
    EXPECT_EQ(tell({{"image/png", "no picture"}}), "string false ; html false ; url false ; image null; files false ");
    // Text as some browsers give HTML: UTF-16 with a byte order mark.
    EXPECT_EQ(tell({{"text/html", std::string("\xFF\xFE<\0b\0>\0\xE9\0", 10)}}), "string false ; html true <b>é; url false ; image none; files false ");
}

// The pictures that go to others are files that a decoder reads back as they were, also when they are larger than
// one block of the PNG's data.
TEST(ClipboardExchangeLikeJavaFX, PicturesForOthers)
{
    const int width = 300, height = 120;
    std::vector<unsigned char> rgba(static_cast<std::size_t>(width) * height * 4);
    for (std::size_t i = 0; i < rgba.size(); ++i)
        rgba[i] = static_cast<unsigned char>(i % 4 == 3 ? 255 - i / 4 % 200 : i * 7 % 251);
    for (const auto& file : {cnaui::detail::encodePng(width, height, rgba), cnaui::detail::encodeBmp(width, height, rgba)})
    {
        cnaui::scene::image::Image image(std::span<const unsigned char>(reinterpret_cast<const unsigned char*>(file.data()), file.size()));
        ASSERT_FALSE(image.isError()) << image.getException();
        ASSERT_EQ(image.getWidth(), width);
        ASSERT_EQ(image.getHeight(), height);
        EXPECT_EQ(cnaui::detail::rgbaOf(image), cnaui::detail::rgbaOf(cnaui::scene::image::Image(width, height, rgba)));
    }
}

// The clipboard of the system reads another application's content while that is there, and its own otherwise.
TEST(ClipboardExchangeLikeJavaFX, OwnContentOrAnotherApplications)
{
    auto& clipboard = Clipboard::getSystemClipboard();
    std::optional<std::set<DataFormat>> foreign;
    ClipboardContent written;
    clipboard.setBackend({[&] { return foreign; },
                          [&](const DataFormat& format) { return format == DataFormat::PLAIN_TEXT ? std::any(std::string("theirs")) : std::any(); },
                          [&](const ClipboardContent& content) {
                              written = content;
                              foreign.reset();
                              return true;
                          }});
    const DataFormat own("application/x-own-exchange");
    EXPECT_TRUE(clipboard.setContent(ClipboardContent().putString("mine").put(own, 42)));
    EXPECT_EQ(written.getString(), "mine");
    EXPECT_EQ(clipboard.getString(), "mine");
    EXPECT_EQ(std::any_cast<int>(clipboard.getContent(own)), 42);
    foreign = std::set<DataFormat>{DataFormat::PLAIN_TEXT};
    EXPECT_TRUE(clipboard.hasString());
    EXPECT_EQ(clipboard.getString(), "theirs");
    EXPECT_FALSE(clipboard.hasContent(own));
    EXPECT_FALSE(clipboard.getContent(own).has_value());
    EXPECT_FALSE(clipboard.hasImage());
    EXPECT_EQ(clipboard.getImage(), nullptr);
    EXPECT_EQ(clipboard.getContentTypes(), (std::set<DataFormat>{DataFormat::PLAIN_TEXT}));
    clipboard.setBackend({});
    clipboard.clear();
}
