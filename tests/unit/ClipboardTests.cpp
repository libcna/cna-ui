// SPDX-License-Identifier: MIT
// The formats of data, what a content tells and what the clipboard gives back, as measured in JavaFX 21 with
// ~/deps/cnaui-javafx-probes/ClipboardLab.java. The values of JavaFX stand in the comments and the expectations.
#include "UiFixture.hpp"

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
