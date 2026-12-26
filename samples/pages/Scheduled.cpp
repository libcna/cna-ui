// SPDX-License-Identifier: MIT
// javafx.concurrent: a ScheduledService that runs a task again and again, restarts after failures with a backoff, keeps its last value,
// and tells its states by WorkerStateEvent.
#include <format>
#include <random>
#include <thread>

#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/concurrent/ScheduledService.hpp>
#include <CNAUI/concurrent/WorkerStateEvent.hpp>
#include <CNAUI/scene/control/ChoiceBox.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using control::Label;
using samples::button;
using samples::row;
using util::Duration;

namespace
{
    /// Rolls a die on another thread; a one is a failure.
    class Dice final : public concurrent::ScheduledService<int>
    {
    public:
        Dice() = default;

    protected:
        std::shared_ptr<concurrent::Task<int>> createTask() override
        {
            class Roll final : public concurrent::Task<int>
            {
            protected:
                int call() override
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(150));
                    static thread_local std::mt19937 random{std::random_device{}()};
                    const int value = std::uniform_int_distribution(1, 6)(random);
                    if (value == 1)
                        throw std::runtime_error("rolled a one");
                    return value;
                }
            };
            return std::make_shared<Roll>();
        }
    };

    const char* stateName(concurrent::WorkerBase::State state)
    {
        static const char* const names[] = {"READY", "SCHEDULED", "RUNNING", "SUCCEEDED", "CANCELLED", "FAILED"};
        return names[static_cast<int>(state)];
    }
}

CNAUI_SAMPLE("javafx.concurrent", "ScheduledService",
             "A ScheduledService rolls a die on another thread every 600 ms after a delay; a one is a failure. With restartOnFailure it tries "
             "again after the period that its backoff strategy makes longer with each failure, until maximumFailureCount; lastValue keeps the "
             "last roll while the next one runs. Each state comes as a WorkerStateEvent.",
             [](samples::Context& context) -> NodePtr {
                 auto dice = std::make_shared<Dice>();
                 dice->setDelay(Duration::millis(300));
                 dice->setPeriod(Duration::millis(600));
                 dice->setRestartOnFailure(true);
                 dice->setMaximumFailureCount(3);
                 auto status = std::make_shared<Label>("READY");
                 const auto show = [dice, status] {
                     status->setText(std::format("{}, last value {}, failures {}, cumulative period {:.0f} ms", stateName(dice->getState()), dice->getLastValue(),
                                                 dice->getCurrentFailureCount(), dice->getCumulativePeriod().toMillis()));
                 };
                 dice->addEventHandler(concurrent::WorkerStateEvent::ANY, [show, &context](concurrent::WorkerStateEvent& e) {
                     context.log(std::string(e.getEventType().getName()));
                     show();
                 });
                 dice->setOnSucceeded([dice, &context](concurrent::WorkerStateEvent&) { context.log(std::format("  rolled {}", dice->getValue())); });
                 dice->setOnFailed([dice, &context](concurrent::WorkerStateEvent&) {
                     context.log(std::format("  failed: {}; gives up: {}", dice->getException() ? "rolled a one" : "?", dice->getState() == concurrent::WorkerBase::State::FAILED));
                 });
                 auto strategy = std::make_shared<control::ChoiceBox<std::string>>(collections::FXCollections::observableArrayList<std::string>("LOGARITHMIC", "LINEAR", "EXPONENTIAL"));
                 strategy->setValue("LOGARITHMIC");
                 strategy->valueProperty().addListener([dice](const auto&, const std::string&, const std::string& now) {
                     dice->setBackoffStrategy(now == "LINEAR"        ? Dice::BackoffStrategy(&Dice::LINEAR_BACKOFF_STRATEGY)
                                              : now == "EXPONENTIAL" ? Dice::BackoffStrategy(&Dice::EXPONENTIAL_BACKOFF_STRATEGY)
                                                                     : Dice::BackoffStrategy(&Dice::LOGARITHMIC_BACKOFF_STRATEGY));
                 });
                 auto root = std::make_shared<layout::VBox>(10, row({button("start", [dice] { if (dice->getState() == concurrent::WorkerBase::State::READY) dice->start(); }),
                                                                      button("cancel", [dice] { dice->cancel(); }), button("restart", [dice] { dice->restart(); }),
                                                                      button("reset", [dice, show] {
                                                                          if (!dice->isRunning())
                                                                              dice->reset();
                                                                          show();
                                                                      })}),
                                                        row({std::make_shared<Label>("backoff strategy"), strategy}), status);
                 samples::keep(*root, dice);
                 samples::keep(*root, std::make_shared<util::ScopedSubscription>(root->sceneProperty().subscribe([dice](Scene* scene) {
                     if (scene == nullptr && dice->isRunning()) // the page was left
                         dice->cancel();
                 })));
                 return root;
             })
