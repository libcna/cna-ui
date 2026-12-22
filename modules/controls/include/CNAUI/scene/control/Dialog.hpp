// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/DialogPane.hpp"
#include "CNAUI/stage/Stage.hpp"
#include "CNAUI/util/Callback.hpp"

namespace cnaui::scene::control
{
    class DialogEvent : public event::Event
    {
    public:
        static const event::EventType<DialogEvent> ANY;
        static const event::EventType<DialogEvent> DIALOG_SHOWING;
        static const event::EventType<DialogEvent> DIALOG_SHOWN;
        static const event::EventType<DialogEvent> DIALOG_HIDING;
        static const event::EventType<DialogEvent> DIALOG_HIDDEN;
        /// The dialog is about to close; consuming the event keeps it open.
        static const event::EventType<DialogEvent> DIALOG_CLOSE_REQUEST;
        explicit DialogEvent(const event::EventType<DialogEvent>& type) : Event(type) {}
        template <typename Source>
        DialogEvent(Source&& source, const event::EventType<DialogEvent>& type) : Event(source, source, type)
        {
        }
    };
    inline constexpr event::EventType<DialogEvent> DialogEvent::ANY{event::Event::ANY, "DIALOG"};
    inline constexpr event::EventType<DialogEvent> DialogEvent::DIALOG_SHOWING{DialogEvent::ANY, "DIALOG_SHOWING"};
    inline constexpr event::EventType<DialogEvent> DialogEvent::DIALOG_SHOWN{DialogEvent::ANY, "DIALOG_SHOWN"};
    inline constexpr event::EventType<DialogEvent> DialogEvent::DIALOG_HIDING{DialogEvent::ANY, "DIALOG_HIDING"};
    inline constexpr event::EventType<DialogEvent> DialogEvent::DIALOG_HIDDEN{DialogEvent::ANY, "DIALOG_HIDDEN"};
    inline constexpr event::EventType<DialogEvent> DialogEvent::DIALOG_CLOSE_REQUEST{DialogEvent::ANY, "DIALOG_CLOSE_REQUEST"};

    /// The part of Dialog that does not depend on the type of the result.
    class DialogBase : public event::EventTarget, public std::enable_shared_from_this<DialogBase>
    {
    public:
        ~DialogBase() override;
        DialogBase(const DialogBase&) = delete;
        DialogBase& operator=(const DialogBase&) = delete;
        CNAUI_PROPERTY(std::shared_ptr<DialogPane>, DialogPane, dialogPane)
        /// These belong to the pane: they are changed there, too.
        /// @{
        [[nodiscard]] beans::property::Property<std::string>& headerTextProperty() { return getDialogPane()->headerTextProperty(); }
        [[nodiscard]] const std::string& getHeaderText() const { return getDialogPane()->getHeaderText(); }
        void setHeaderText(std::string text) { getDialogPane()->setHeaderText(std::move(text)); }
        [[nodiscard]] beans::property::Property<std::string>& contentTextProperty() { return getDialogPane()->contentTextProperty(); }
        [[nodiscard]] const std::string& getContentText() const { return getDialogPane()->getContentText(); }
        void setContentText(std::string text) { getDialogPane()->setContentText(std::move(text)); }
        [[nodiscard]] beans::property::Property<NodePtr>& graphicProperty() { return getDialogPane()->graphicProperty(); }
        [[nodiscard]] NodePtr getGraphic() const { return getDialogPane()->getGraphic(); }
        void setGraphic(NodePtr graphic) { getDialogPane()->setGraphic(std::move(graphic)); }
        /// @}
        [[nodiscard]] beans::property::Property<std::string>& titleProperty() { return stage_.titleProperty(); }
        [[nodiscard]] const std::string& getTitle() const { return stage_.getTitle(); }
        void setTitle(std::string title) { stage_.setTitle(std::move(title)); }
        [[nodiscard]] beans::property::Property<bool>& resizableProperty() { return stage_.resizableProperty(); }
        [[nodiscard]] bool isResizable() const { return stage_.isResizable(); }
        void setResizable(bool resizable) { stage_.setResizable(resizable); }
        [[nodiscard]] beans::property::ReadOnlyProperty<bool>& showingProperty() { return stage_.showingProperty(); }
        [[nodiscard]] bool isShowing() const { return stage_.isShowing(); }
#define CNAUI_DIALOG_SIZE(Name, field)                                                                          \
    [[nodiscard]] beans::property::Property<double>& field##Property() { return stage_.field##Property(); }    \
    [[nodiscard]] double get##Name() const { return stage_.get##Name(); }                                      \
    void set##Name(double value) { stage_.set##Name(value); }
        CNAUI_DIALOG_SIZE(X, x)
        CNAUI_DIALOG_SIZE(Y, y)
        CNAUI_DIALOG_SIZE(Width, width)
        CNAUI_DIALOG_SIZE(Height, height)
#undef CNAUI_DIALOG_SIZE
        /// Before the dialog is shown the first time. @{
        void initOwner(stage::Window* owner) { stage_.initOwner(owner); }
        [[nodiscard]] stage::Window* getOwner() const { return stage_.getOwner(); }
        void initModality(stage::Modality modality) { stage_.initModality(modality); }
        [[nodiscard]] stage::Modality getModality() const { return stage_.getModality(); }
        void initStyle(stage::StageStyle style) { stage_.initStyle(style); }
        /// @}
        /// A dialog made with std::make_shared stays alive while it is shown, so that
        /// `std::make_shared<Alert>(Alert::AlertType::INFORMATION, "Done")->show()` works as in JavaFX.
        void show();
        /// Closes the dialog as if by its cancel button. A dialog with several buttons, none of them
        /// for cancelling, stays open until it has a result.
        void close() { finish(std::nullopt); }
        void hide() { close(); }
#define CNAUI_DIALOG_EVENT(Name, TYPE)                                                                                                                            \
    [[nodiscard]] beans::property::Property<event::EventHandler<DialogEvent>>& on##Name##Property() { return eventHandlerProperty(DialogEvent::TYPE, "on" #Name); } \
    [[nodiscard]] event::EventHandler<DialogEvent> getOn##Name() const { return getEventHandler(DialogEvent::TYPE); }                                            \
    void setOn##Name(event::EventHandler<DialogEvent> handler) { on##Name##Property().set(std::move(handler)); }
        CNAUI_DIALOG_EVENT(Showing, DIALOG_SHOWING)
        CNAUI_DIALOG_EVENT(Shown, DIALOG_SHOWN)
        CNAUI_DIALOG_EVENT(Hiding, DIALOG_HIDING)
        CNAUI_DIALOG_EVENT(Hidden, DIALOG_HIDDEN)
        CNAUI_DIALOG_EVENT(CloseRequest, DIALOG_CLOSE_REQUEST)
#undef CNAUI_DIALOG_EVENT
        void buildEventDispatchChain(event::EventDispatchChain& chain) override { chain.prepend(*this, nullptr); }

        /// @internal A button was used, or the dialog closed without one.
        void finish(const std::optional<ButtonType>& button);

    protected:
        DialogBase();
        void waitUntilClosed();
        void closeNow();
        [[nodiscard]] virtual bool hasResult() const = 0;
        /// Makes the result out of the button.
        virtual void takeResult(const std::optional<ButtonType>& button) = 0;
        virtual void forgetResult() = 0;
        bool closing_ = false;

    private:
        void open();
        stage::Stage stage_;
        css::OwnedProperty<std::shared_ptr<DialogPane>> dialogPane_;
        std::shared_ptr<DialogPane> installed_;
        std::shared_ptr<DialogBase> shownSelf_;
    };

    /// A window that asks the user for something. The result has the type R.
    ///
    /// showAndWait() needs a standalone application. Inside a game use show() and read getResult()
    /// in a handler set with setOnHidden(); the dialog must live until then.
    template <typename R>
    class Dialog : public DialogBase
    {
    public:
        /// Gets the button, or nothing when the dialog was closed in another way.
        using ResultConverter = util::Callback<const std::optional<ButtonType>&, std::optional<R>>;
        Dialog()
            : result_(this, "result", std::nullopt,
                      [this] {
                          if (getResult() && !closing_ && isShowing())
                              closeNow();
                      }),
              resultConverter_(this, "resultConverter", nullptr)
        {
        }
        [[nodiscard]] beans::property::Property<std::optional<R>>& resultProperty() { return result_; }
        [[nodiscard]] const std::optional<R>& getResult() const { return result_.get(); }
        /// Setting a result closes the dialog.
        void setResult(std::optional<R> result) { result_.set(std::move(result)); }
        /// Makes the result out of the button that was used. Without one, a dialog whose results
        /// are button types returns the button.
        CNAUI_PROPERTY(ResultConverter, ResultConverter, resultConverter)
        /// Shows the dialog and returns its result when it is closed.
        std::optional<R> showAndWait()
        {
            waitUntilClosed();
            return getResult();
        }

    protected:
        [[nodiscard]] bool hasResult() const override { return getResult().has_value(); }
        void takeResult(const std::optional<ButtonType>& button) override
        {
            if (getResultConverter())
                setResult(getResultConverter()(button));
            else if constexpr (std::is_same_v<R, ButtonType>)
                setResult(button);
            else
                setResult(std::nullopt);
        }
        void forgetResult() override { result_.set(std::nullopt); }

    private:
        css::OwnedProperty<std::optional<R>> result_;
        css::OwnedProperty<ResultConverter> resultConverter_;
    };
}
