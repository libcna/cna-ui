// SPDX-License-Identifier: MIT
// The clipboard of the system with the windows of SDL. On SDL's dummy driver (as ctest runs it) the content goes
// through SDL within the process. On a real X server, with xclip and ImageMagick installed, it is exchanged with
// those other programs as JavaFX exchanges it (tools/javafx-probes/ClipboardExchangeLab.java):
//   xvfb-run -a env CNA_GRAPHICS_RENDERER=OPENGLES3 SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy
//       build/tests/cnaui_render_tests --gtest_filter='SystemClipboard.*'
#include <gtest/gtest.h>
#include <atomic>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <thread>
#include <vector>
#include "CNAUI/application/Application.hpp"
#include "CNAUI/application/Platform.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/image/PixelWriter.hpp"
#include "CNAUI/scene/image/WritableImage.hpp"
#include "CNAUI/scene/input/Clipboard.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/paint/Color.hpp"
#include "CNAUI/stage/Stage.hpp"
#if defined(CNAUI_TEST_HAS_SDL3)
#include <SDL3/SDL.h>
#endif

using namespace cnaui;
using scene::input::Clipboard;
using scene::input::ClipboardContent;

namespace
{
    struct Seen
    {
        std::string sdlText;          ///< what SDL itself gives as text of the clipboard
        bool exchanged = false;       ///< whether the other programs were there to try it with
        std::string targets, uriList, text, pixels;
        bool foreignImage = false, foreignFiles = false, ownAgain = false;
        std::string foreignColor, foreignFile;
    };
    Seen seen;

    /// Output of a shell command.
    std::string shell(const std::string& command)
    {
        std::string out;
        if (FILE* pipe = ::popen(command.c_str(), "r"))
        {
            char buffer[4096];
            for (std::size_t n; (n = std::fread(buffer, 1, sizeof buffer, pipe)) > 0;)
                out.append(buffer, n);
            ::pclose(pipe);
        }
        return out;
    }

    class Exchange final : public application::Application
    {
    public:
        void start(stage::Stage& primary) override
        {
            primary.setScene(std::make_shared<scene::Scene>(std::make_shared<scene::layout::Pane>(), 200, 100));
            primary.show();
            auto image = std::make_shared<scene::image::WritableImage>(3, 2);
            image->getPixelWriter()->setColor(0, 0, scene::paint::Color::RED);
            image->getPixelWriter()->setColor(1, 0, scene::paint::Color::rgb(0, 255, 0, 0.5));
            image->getPixelWriter()->setColor(2, 1, scene::paint::Color::rgb(10, 20, 30));
            Clipboard::getSystemClipboard().setContent(ClipboardContent().putString("héllo").putImage(image).putFiles({dir_ / "a b.txt"}));
#if defined(CNAUI_TEST_HAS_SDL3)
            if (char* text = SDL_GetClipboardText())
            {
                seen.sdlText = text;
                SDL_free(text);
            }
            const char* driver = SDL_GetCurrentVideoDriver();
            const bool x11 = driver != nullptr && std::string(driver) == "x11";
#else
            const bool x11 = false;
#endif
            if (!x11 || shell("command -v xclip > /dev/null && command -v convert > /dev/null && echo yes") != "yes\n")
                return application::Platform::exit();
            seen.exchanged = true;
            std::filesystem::create_directories(dir_);
            // The other programs run away from the application thread, which must answer them.
            worker_ = std::thread([this] {
                const std::string out = "xclip -selection clipboard -o -t ";
                seen.targets = shell(out + "TARGETS | sort | tr '\\n' ' '");
                seen.uriList = shell(out + "text/uri-list");
                seen.text = shell(out + "UTF8_STRING");
                seen.pixels = shell(out + "image/png > '" + (dir_ / "out.png").string() + "' && convert '" + (dir_ / "out.png").string() + "' -depth 8 txt:- | grep -o '#[0-9A-F]\\{8\\}' | tr '\\n' ' '");
                shell("convert -size 1x1 'xc:#0A141E' '" + (dir_ / "in.png").string() + "' && (xclip -selection clipboard -i -t image/png '" + (dir_ / "in.png").string() + "' > /dev/null 2>&1 &)");
                phase_ = 1;
            });
            poll();
        }

        void stop() override
        {
            if (worker_.joinable())
                worker_.join();
        }

    private:
        /// Looks each frame for what has happened, a few seconds at most.
        void poll()
        {
            application::Platform::runLater([this] {
                auto& clipboard = Clipboard::getSystemClipboard();
                if (++frames_ > 400)
                    return application::Platform::exit();
                // The content of xclip has a picture alone, unlike the application's own.
                if (phase_ == 1 && clipboard.hasImage() && !clipboard.hasString())
                {
                    seen.foreignImage = true;
                    if (const auto image = clipboard.getImage())
                        seen.foreignColor = image->getColor(0, 0).toString();
                    phase_ = 2;
                    worker_.join();
                    worker_ = std::thread([this] {
                        std::ofstream(dir_ / "list.txt") << "file://" << (dir_ / "a%20b.txt").string() << "\r\n";
                        shell("xclip -selection clipboard -i -t text/uri-list '" + (dir_ / "list.txt").string() + "' > /dev/null 2>&1 &");
                        phase_ = 3;
                    });
                }
                else if (phase_ == 3 && clipboard.hasFiles() && !clipboard.hasImage())
                {
                    seen.foreignFiles = true;
                    seen.foreignFile = clipboard.getFiles().empty() ? "" : clipboard.getFiles().front().string();
                    clipboard.setContent(ClipboardContent().putString("own again"));
                    seen.ownAgain = clipboard.getString() == "own again" && !clipboard.hasImage() && !clipboard.hasFiles();
                    return application::Platform::exit();
                }
                poll();
            });
        }

        std::filesystem::path dir_ = std::filesystem::current_path() / "system-clipboard-test";
        std::thread worker_;
        std::atomic<int> phase_ = 0;
        int frames_ = 0;
    };
}

TEST(SystemClipboard, ExchangedWithOtherApplicationsLikeJavaFX)
{
    seen = {};
    char name[] = "test";
    char* arguments[] = {name};
    ASSERT_EQ(application::Application::launch<Exchange>(1, arguments), 0);
#if defined(CNAUI_TEST_HAS_SDL3)
    EXPECT_EQ(seen.sdlText, "héllo"); // the text went through SDL
#endif
    if (!seen.exchanged)
    {
        std::printf("SystemClipboard: no X server with xclip and ImageMagick, the clipboard was tried within the process alone\n");
        return;
    }
    const std::string dir = (std::filesystem::current_path() / "system-clipboard-test").string();
    EXPECT_NE(seen.targets.find("UTF8_STRING"), std::string::npos) << seen.targets;
    EXPECT_NE(seen.targets.find("image/png"), std::string::npos) << seen.targets;
    EXPECT_NE(seen.targets.find("text/uri-list"), std::string::npos) << seen.targets;
    EXPECT_EQ(seen.uriList, "file://" + dir + "/a%20b.txt\r\n");
    EXPECT_EQ(seen.text, "héllo");
    // ImageMagick reads the picture: red, green at half, (unset) transparent, ..., the colour of (2, 1)
    EXPECT_EQ(seen.pixels, "#FF0000FF #00FF0080 #00000000 #00000000 #00000000 #0A141EFF ");
    EXPECT_TRUE(seen.foreignImage);
    EXPECT_EQ(seen.foreignColor, "0x0a141eff");
    EXPECT_TRUE(seen.foreignFiles);
    EXPECT_EQ(seen.foreignFile, dir + "/a b.txt");
    EXPECT_TRUE(seen.ownAgain);
    std::error_code error;
    std::filesystem::remove_all(dir, error);
}
