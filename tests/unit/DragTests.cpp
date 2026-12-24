// SPDX-License-Identifier: MIT
// The expected orders of events were observed in JavaFX 21.
#include "UiFixture.hpp"

#include "CNAUI/scene/input/Clipboard.hpp"
#include "CNAUI/scene/input/DragEvent.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::input;
using cnaui::scene::layout::HBox;
using cnaui::scene::layout::Pane;
using cnaui::scene::shape::Rectangle;

class Drag : public cnaui::test::UiTest
{
protected:
    static std::string nameOf(cnaui::event::EventTarget* target)
    {
        const auto* node = dynamic_cast<Node*>(target);
        return node != nullptr ? node->getId() : target != nullptr ? "scene" : "-";
    }
    void watch(Node& node)
    {
        node.addEventHandler(DragEvent::ANY, [this, &node](DragEvent& e) {
            note(node.getId() + " " + std::string(e.getEventType().getName()) + " " + nameOf(e.getTarget()) + " " + (e.getTransferMode() ? std::string(e.getTransferMode()->name()) : "null"));
        });
        node.addEventHandler(MouseEvent::ANY, [this, &node](MouseEvent& e) {
            if (&e.getEventType() != &MouseEvent::MOUSE_MOVED && &e.getEventType() != &MouseEvent::MOUSE_DRAGGED)
                note(node.getId() + " " + std::string(e.getEventType().getName()) + " " + nameOf(e.getTarget()));
        });
    }
    void note(const std::string& line)
    {
        if (log.empty() || log.back() != line)
            log.push_back(line);
    }
    void SetUp() override
    {
        a->setId("A");
        b->setId("B");
        inner->setId("IN");
        root->setId("ROOT");
        show(root, 300, 100);
        for (Node* node : std::vector<Node*>{a.get(), b.get(), inner.get(), root.get()})
            watch(*node);
    }
    /// A drag from A across the gap to B, without the release.
    void dragToB()
    {
        press({30, 30});
        host.mouseMoved({50, 30});
        log.clear();
        for (const double x : {52, 70, 110})
            host.mouseMoved({x, 30});
    }
    void offerText(std::array<TransferMode, 2> modes = TransferMode::COPY_OR_MOVE)
    {
        a->setOnDragDetected([this, modes](MouseEvent& e) {
            a->startDragAndDrop(modes).setContent(ClipboardContent().putString("hi"));
            e.consume();
        });
    }

    std::shared_ptr<Rectangle> a = std::make_shared<Rectangle>(60, 60), b = std::make_shared<Rectangle>(60, 60);
    std::shared_ptr<HBox> inner = std::make_shared<HBox>(b), root = std::make_shared<HBox>(20, a, inner);
    std::vector<std::string> log;
};

TEST_F(Drag, FullDrag)
{
    a->setOnDragDetected([this](MouseEvent&) { a->startFullDrag(); });
    cnaui::event::EventTarget* source = nullptr;
    b->setOnMouseDragReleased([&](MouseDragEvent& e) { source = e.getGestureSource(); });
    dragToB();
    release({110, 30});
    const std::vector<std::string> expected{
        "ROOT MOUSE-DRAG_ENTERED ROOT", "A MOUSE-DRAG_ENTERED A", "ROOT MOUSE-DRAG_ENTERED_TARGET A", "A MOUSE-DRAG_OVER A", "ROOT MOUSE-DRAG_OVER A", "A MOUSE_EXITED A", "ROOT MOUSE_EXITED_TARGET A",
        "A MOUSE-DRAG_EXITED A", "ROOT MOUSE-DRAG_EXITED_TARGET A", "ROOT MOUSE-DRAG_OVER ROOT", "IN MOUSE-DRAG_ENTERED IN", "ROOT MOUSE-DRAG_ENTERED_TARGET IN", "B MOUSE-DRAG_ENTERED B",
        "IN MOUSE-DRAG_ENTERED_TARGET B", "ROOT MOUSE-DRAG_ENTERED_TARGET B", "B MOUSE-DRAG_OVER B", "IN MOUSE-DRAG_OVER B", "ROOT MOUSE-DRAG_OVER B", "B MOUSE-DRAG_RELEASED B", "IN MOUSE-DRAG_RELEASED B",
        "ROOT MOUSE-DRAG_RELEASED B", "A MOUSE_RELEASED A", "ROOT MOUSE_RELEASED A", "ROOT MOUSE_CLICKED ROOT"};
    ASSERT_GE(log.size(), expected.size());
    EXPECT_EQ(std::vector(log.begin(), log.begin() + static_cast<std::ptrdiff_t>(expected.size())), expected);
    EXPECT_EQ(source, a.get());
    EXPECT_THROW(a->startFullDrag(), std::logic_error);
}

TEST_F(Drag, DropMovesData)
{
    offerText();
    std::string received;
    b->setOnDragOver([this](DragEvent& e) {
        EXPECT_EQ(e.getGestureSource(), a.get());
        e.acceptTransferModes(TransferMode::MOVE);
        EXPECT_EQ(e.getAcceptingObject(), b.get());
        e.consume();
    });
    b->setOnDragDropped([&](DragEvent& e) {
        received = e.getDragboard().getString();
        EXPECT_EQ(e.getGestureTarget(), b.get());
        EXPECT_EQ(e.getX(), 30);
        e.setDropCompleted(true);
        e.consume();
    });
    press({30, 30});
    log.clear();
    host.mouseMoved({50, 30});
    EXPECT_TRUE(host.isDragging());
    EXPECT_FALSE(a->isPressed());
    EXPECT_EQ(log, (std::vector<std::string>{"A DRAG_DETECTED A", "ROOT MOUSE_EXITED ROOT", "A MOUSE_EXITED A", "ROOT MOUSE_EXITED_TARGET A"}));
    log.clear();
    for (const double x : {52, 70, 110})
        host.mouseMoved({x, 30});
    release({110, 30});
    EXPECT_EQ(log, (std::vector<std::string>{
                       "ROOT DRAG_ENTERED ROOT COPY", "A DRAG_ENTERED A COPY", "ROOT DRAG_ENTERED_TARGET A COPY", "A DRAG_OVER A COPY", "ROOT DRAG_OVER A COPY", "A DRAG_EXITED A COPY", "ROOT DRAG_EXITED_TARGET A COPY",
                       "ROOT DRAG_OVER ROOT COPY", "IN DRAG_ENTERED IN COPY", "ROOT DRAG_ENTERED_TARGET IN COPY", "B DRAG_ENTERED B COPY", "IN DRAG_ENTERED_TARGET B COPY", "ROOT DRAG_ENTERED_TARGET B COPY",
                       "B DRAG_OVER B COPY", "B DRAG_DROPPED B MOVE", "ROOT DRAG_EXITED ROOT MOVE", "IN DRAG_EXITED IN MOVE", "ROOT DRAG_EXITED_TARGET IN MOVE", "B DRAG_EXITED B MOVE", "IN DRAG_EXITED_TARGET B MOVE",
                       "ROOT DRAG_EXITED_TARGET B MOVE", "A DRAG_DONE A MOVE", "ROOT DRAG_DONE A MOVE", "ROOT MOUSE_ENTERED ROOT", "IN MOUSE_ENTERED IN", "ROOT MOUSE_ENTERED_TARGET IN", "B MOUSE_ENTERED B",
                       "IN MOUSE_ENTERED_TARGET B", "ROOT MOUSE_ENTERED_TARGET B"}));
    EXPECT_EQ(received, "hi");
    EXPECT_FALSE(host.isDragging());
}

TEST_F(Drag, RefusedIncompleteAndCancelled)
{
    offerText();
    std::vector<std::string> done;
    int drops = 0;
    a->setOnDragDone([&](DragEvent& e) { done.push_back(e.getTransferMode() ? std::string(e.getTransferMode()->name()) : "null"); });
    b->setOnDragDropped([&](DragEvent&) { ++drops; });
    dragToB();
    release({110, 30});
    EXPECT_EQ(drops, 0);
    // Accepted, but the handler does not call setDropCompleted().
    b->setOnDragOver([](DragEvent& e) { e.acceptTransferModes(TransferMode::ANY); });
    dragToB();
    release({110, 30});
    EXPECT_EQ(drops, 1);
    dragToB();
    type(KeyCode::ESCAPE);
    EXPECT_FALSE(host.isDragging());
    release({110, 30});
    EXPECT_EQ(drops, 1);
    EXPECT_EQ(done, (std::vector<std::string>{"null", "null", "null"}));
    // A click works again afterwards.
    log.clear();
    click(*b);
    EXPECT_NE(std::ranges::find(log, "B MOUSE_CLICKED B"), log.end());
}

TEST_F(Drag, TransferModes)
{
    offerText();
    std::optional<TransferMode> asked, accepted;
    b->setOnDragOver([&](DragEvent& e) {
        asked = e.getTransferMode();
        e.acceptTransferModes(TransferMode::ANY);
        accepted = e.getAcceptedTransferMode();
    });
    dragToB();
    host.mouseMoved({111, 30}, {.shift = true});
    EXPECT_EQ(asked, TransferMode::MOVE);
    EXPECT_EQ(accepted, TransferMode::MOVE);
    host.mouseMoved({112, 30}, {.shift = true, .control = true}); // a link is not offered
    EXPECT_EQ(asked, TransferMode::COPY);
    b->setOnDragOver([&](DragEvent& e) {
        e.acceptTransferModes(TransferMode::LINK);
        accepted = e.getAcceptedTransferMode();
    });
    host.mouseMoved({113, 30});
    EXPECT_FALSE(accepted.has_value());
    release({113, 30});
}

TEST_F(Drag, NothingOnTheBoard)
{
    a->setOnDragDetected([this](MouseEvent&) { a->startDragAndDrop(TransferMode::COPY); });
    dragToB();
    EXPECT_FALSE(host.isDragging());
    release({110, 30});
    EXPECT_NE(std::ranges::find(log, "A MOUSE_RELEASED A"), log.end());
}

TEST_F(Drag, SourceMayVanish)
{
    offerText();
    dragToB();
    root->getChildren().removeAt(0);
    a.reset();
    frame();
    release({110, 30});
    EXPECT_FALSE(host.isDragging());
}

TEST_F(Drag, FilesOfOtherApplications)
{
    Files files;
    b->setOnDragOver([](DragEvent& e) {
        if (e.getDragboard().hasFiles() && e.getGestureSource() == nullptr)
            e.acceptTransferModes(TransferMode::COPY);
    });
    b->setOnDragDropped([&](DragEvent& e) {
        files = e.getDragboard().getFiles();
        e.setDropCompleted(true);
    });
    EXPECT_FALSE(host.filesDropped({30, 30}, {"/tmp/a.txt"}));
    EXPECT_TRUE(host.filesDropped({110, 30}, {"/tmp/a.txt", "/tmp/b.txt"}));
    EXPECT_EQ(files, (Files{"/tmp/a.txt", "/tmp/b.txt"}));
}

TEST_F(Drag, DetectionCanBeChanged)
{
    a->setOnMousePressed([](MouseEvent& e) { e.setDragDetect(true); });
    int detected = 0;
    a->setOnDragDetected([&](MouseEvent&) { ++detected; });
    press({30, 30});
    EXPECT_EQ(detected, 1);
    host.mouseMoved({60, 30});
    EXPECT_EQ(detected, 1);
    release({60, 30});
    a->setOnMousePressed(nullptr);
    a->setOnMouseDragged([](MouseEvent& e) { e.setDragDetect(false); });
    press({30, 30});
    host.mouseMoved({60, 30});
    EXPECT_EQ(detected, 1);
    release({60, 30});
}

TEST_F(Drag, ClipboardFormats)
{
    auto& clipboard = Clipboard::getSystemClipboard();
    // A clipboard of the system that holds text alone, as CNA's without SDL: what this application wrote is its own
    // as long as the text there is the same.
    std::string shared, written;
    clipboard.setBackend({[&]() -> std::optional<std::set<DataFormat>> {
                              if (shared == written)
                                  return std::nullopt;
                              return std::set<DataFormat>{DataFormat::PLAIN_TEXT};
                          },
                          [&](const DataFormat& format) { return format == DataFormat::PLAIN_TEXT ? std::any(shared) : std::any(); },
                          [&](const ClipboardContent& content) {
                              shared = written = content.getString();
                              return true;
                          }});
    const DataFormat own("application/x-own");
    clipboard.setContent(ClipboardContent().putString("text").putHtml("<b>text</b>").put(own, 42));
    EXPECT_EQ(shared, "text");
    EXPECT_EQ(clipboard.getHtml(), "<b>text</b>");
    EXPECT_EQ(std::any_cast<int>(clipboard.getContent(DataFormat("application/x-own"))), 42);
    EXPECT_EQ(clipboard.getContentTypes(), (std::set<DataFormat>{DataFormat::PLAIN_TEXT, DataFormat::HTML, own}));
    shared = "from elsewhere";
    EXPECT_EQ(clipboard.getString(), "from elsewhere");
    EXPECT_FALSE(clipboard.hasHtml());
    clipboard.setBackend({});
    clipboard.clear();
    EXPECT_TRUE(clipboard.getContentTypes().empty());
}

TEST_F(Drag, DetailsOfTheInput)
{
    using namespace cnaui::scene::input;
    auto pane = std::make_shared<Pane>();
    auto box = std::make_shared<cnaui::scene::shape::Rectangle>(20, 10, 50, 50);
    pane->getChildren().add(box);
    show(pane);
    std::string seen;
    pane->setOnMousePressed([&](MouseEvent& e) {
        const auto pick = e.getPickResult();
        seen += pick.getIntersectedNode() == box.get() ? "box " : pick.getIntersectedNode() == pane.get() ? "root " : "none ";
        seen += std::to_string(static_cast<int>(pick.getIntersectedPoint().getX())) + (e.isBackButtonDown() ? " back " : " ") + (e.isForwardButtonDown() ? "forward " : "");
    });
    click(Point2D(25, 20), MouseButton::BACK);
    click(Point2D(5, 5), MouseButton::FORWARD);
    EXPECT_EQ(seen, "box 25 back root 5 forward ");

    pane->setOnScroll([&](ScrollEvent& e) {
        EXPECT_EQ(e.getTextDeltaY(), -3);
        EXPECT_EQ(e.getTextDeltaYUnits(), ScrollEvent::VerticalTextScrollUnits::LINES);
        EXPECT_EQ(e.getTotalDeltaY(), 0);
        EXPECT_FALSE(e.isDirect());
        seen = "scrolled";
    });
    host.scrolled(Point2D(5, 5), 0, -40);
    EXPECT_EQ(seen, "scrolled");
    EXPECT_EQ(DataFormat::lookupMimeType("text/html"), DataFormat::HTML);
    EXPECT_FALSE(DataFormat::lookupMimeType("text/unheard-of").has_value());
    EXPECT_EQ(ClipboardContent().putFilesByPath({"/a", "/b"}).getFiles().size(), 2U);
}

TEST_F(Drag, TextOfInputMethods)
{
    class Requests final : public cnaui::scene::input::InputMethodRequests
    {
        Point2D getTextLocation(int) override { return {30, 40}; }
        int getLocationOffset(int, int) override { return 0; }
        void cancelLatestCommittedText() override {}
        std::string getSelectedText() override { return {}; }
    };
    auto pane = std::make_shared<Pane>();
    pane->setTranslateX(10);
    show(pane);
    EXPECT_FALSE(pane->textInputArea().has_value());
    pane->setInputMethodRequests(std::make_shared<Requests>());
    EXPECT_EQ(pane->textInputArea()->getMinX(), 20);
}

// Every event of a drag and drop, in the order of JavaFX 21 (tools/javafx-probes/DragLab.java, driven by xdotool).
// Mouse events are written only for the node that they are meant for, drag events for every node that hears them.
class DragLikeJavaFX : public cnaui::test::UiTest
{
protected:
    void watch(const NodePtr& node, const std::string& name)
    {
        const std::pair<const cnaui::event::EventType<DragEvent>*, const char*> drags[] = {{&DragEvent::DRAG_ENTERED, "entered"},         {&DragEvent::DRAG_EXITED, "exited"},
                                                                                             {&DragEvent::DRAG_OVER, "over"},               {&DragEvent::DRAG_DROPPED, "dropped"},
                                                                                             {&DragEvent::DRAG_DONE, "done"},               {&DragEvent::DRAG_ENTERED_TARGET, "entered_target"},
                                                                                             {&DragEvent::DRAG_EXITED_TARGET, "exited_target"}};
        const auto mode = [](const std::optional<TransferMode>& value) { return !value ? "null" : *value == TransferMode::MOVE ? "MOVE" : *value == TransferMode::COPY ? "COPY" : "LINK"; };
        for (const auto& [type, text] : drags)
            subscriptions.emplace_back(node->addEventHandler(*type, [this, name, type = type, text = std::string(text), mode](DragEvent& event) {
                std::string detail;
                if (type == &DragEvent::DRAG_DONE)
                    detail = std::string("(") + mode(event.getTransferMode()) + ")";
                else if (type == &DragEvent::DRAG_DROPPED)
                    detail = std::string("(") + mode(event.getAcceptedTransferMode()) + "," + event.getDragboard().getString() + ")";
                say(name + ":" + text + detail);
            }));
        const std::pair<const cnaui::event::EventType<MouseEvent>*, const char*> mice[] = {{&MouseEvent::MOUSE_PRESSED, "pressed"}, {&MouseEvent::MOUSE_RELEASED, "released"},
                                                                                             {&MouseEvent::MOUSE_CLICKED, "clicked"}, {&MouseEvent::DRAG_DETECTED, "drag_detected"},
                                                                                             {&MouseEvent::MOUSE_ENTERED, "entered"}, {&MouseEvent::MOUSE_EXITED, "exited"}};
        for (const auto& [type, text] : mice)
            subscriptions.emplace_back(node->addEventHandler(*type, [this, name, raw = node.get(), text = std::string(text)](MouseEvent& event) {
                if (dynamic_cast<Node*>(event.getTarget()) == raw)
                    say(name + ":" + text);
            }));
    }
    void say(const std::string& text)
    {
        if (text == last && text.find("over") != std::string::npos)
            return; // one of several over the same node
        last = text;
        log += text + " ";
    }
    /// Presses at the first place, moves through the others and lets go at the last.
    std::string dragged(std::initializer_list<Point2D> places)
    {
        const auto* at = places.begin();
        host.mouseMoved(*at);
        frame();
        host.mousePressed(*at, MouseButton::PRIMARY);
        frame();
        for (++at; at != places.end(); ++at)
        {
            host.mouseMoved(*at);
            frame();
        }
        host.mouseReleased(*(places.end() - 1), MouseButton::PRIMARY);
        frame();
        frame();
        std::string text = std::exchange(log, {});
        last.clear();
        while (!text.empty() && text.back() == ' ')
            text.pop_back();
        return text;
    }
    std::string log, last;
    std::vector<cnaui::util::ScopedSubscription> subscriptions;
};

TEST_F(DragLikeJavaFX, EveryEvent)
{
    auto source = std::make_shared<Rectangle>(20, 20, 60, 60), accepts = std::make_shared<Rectangle>(120, 20, 60, 60), refuses = std::make_shared<Rectangle>(220, 20, 60, 60);
    auto root = std::make_shared<Pane>(source, accepts, refuses);
    watch(source, "source");
    watch(accepts, "accepts");
    watch(refuses, "refuses");
    watch(root, "root");
    std::vector<TransferMode> offered{TransferMode::COPY, TransferMode::MOVE};
    TransferMode wanted = TransferMode::MOVE;
    bool completes = true;
    source->setOnDragDetected([&](MouseEvent& event) {
        Dragboard& board = offered.size() == 2 ? source->startDragAndDrop(TransferMode::COPY, TransferMode::MOVE) : source->startDragAndDrop(offered.front());
        ClipboardContent content;
        content.putString("hello");
        board.setContent(content);
        say("started");
        event.consume();
    });
    accepts->setOnDragOver([&](DragEvent& event) {
        if (event.getDragboard().hasString())
            event.acceptTransferModes(wanted);
        event.consume();
    });
    accepts->setOnDragDropped([&](DragEvent& event) {
        event.setDropCompleted(completes);
        event.consume();
    });
    show(root, 300, 120);
    host.mouseMoved({290, 110});
    frame();
    log.clear();
    const std::string start = "source:entered source:pressed source:drag_detected started root:exited source:exited root:entered root:entered_target source:entered source:entered_target "
                              "root:entered_target source:over root:over ";
    const std::string toAccepts = "source:exited source:exited_target root:exited_target accepts:entered accepts:entered_target root:entered_target accepts:over ";
    const std::string leaveAccepts = "root:exited root:exited_target accepts:exited accepts:exited_target root:exited_target ";

    EXPECT_EQ(dragged({{50, 50}, {58, 58}, {70, 60}, {130, 50}, {150, 50}}), start + toAccepts + "accepts:dropped(MOVE,hello) " + leaveAccepts + "source:done(MOVE) root:done(MOVE) root:entered accepts:entered");
    EXPECT_EQ(dragged({{50, 50}, {58, 58}, {70, 60}, {150, 50}, {200, 50}, {250, 50}}),
              "accepts:exited " + start + toAccepts +
                  "accepts:exited accepts:exited_target root:exited_target root:over refuses:entered refuses:entered_target root:entered_target refuses:over root:over root:exited root:exited_target "
                  "refuses:exited refuses:exited_target root:exited_target source:done(null) root:done(null) root:entered refuses:entered");
    // A drop that was not completed: no mode at the end, as the documentation of JavaFX says. JavaFX 21 on Linux
    // tells MOVE here all the same.
    completes = false;
    EXPECT_EQ(dragged({{50, 50}, {58, 58}, {70, 60}, {130, 50}, {150, 50}}),
              "refuses:exited " + start + toAccepts + "accepts:dropped(MOVE,hello) " + leaveAccepts + "source:done(null) root:done(null) root:entered accepts:entered");
    completes = true;
    offered = {TransferMode::COPY}; // MOVE is wanted and not offered: no drop
    EXPECT_EQ(dragged({{50, 50}, {58, 58}, {70, 60}, {130, 50}, {150, 50}}), "accepts:exited " + start + toAccepts + leaveAccepts + "source:done(null) root:done(null) root:entered accepts:entered");
    wanted = TransferMode::COPY;
    EXPECT_EQ(dragged({{50, 50}, {58, 58}, {70, 60}, {130, 50}, {150, 50}}),
              "accepts:exited " + start + toAccepts + "accepts:dropped(COPY,hello) " + leaveAccepts + "source:done(COPY) root:done(COPY) root:entered accepts:entered");
    EXPECT_EQ(dragged({{50, 50}, {58, 58}, {66, 62}}), "accepts:exited " + start + "root:exited root:exited_target source:exited source:exited_target root:exited_target source:done(null) root:done(null) root:entered source:entered");
    EXPECT_EQ(dragged({{50, 50}, {58, 58}, {70, 60}, {150, 100}, {150, 110}}),
              "source:pressed source:drag_detected started root:exited source:exited root:entered root:entered_target source:entered source:entered_target root:entered_target source:over root:over "
              "source:exited source:exited_target root:exited_target root:over root:exited root:exited_target source:done(null) root:done(null) root:entered");
}
