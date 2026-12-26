// SPDX-License-Identifier: MIT
// The samples of CNAUI: a page for each JavaFX class that CNAUI has. Choose a class on the left; the page shows it in its
// cases, and the log below it tells what happened.
//
//   samples                 the browser
//   samples --page=Button   opens at the page of a class
//   samples --list          prints the pages
//   samples --all           shows every page for a few frames and prints what failed; ends with "failures 0" if none did
#include <cstdio>
#include <exception>
#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <CNAUI/animation/AnimationTimer.hpp>
#include <CNAUI/application/Application.hpp>
#include <CNAUI/application/Platform.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/ListView.hpp>
#include <CNAUI/scene/control/ScrollPane.hpp>
#include <CNAUI/scene/control/SplitPane.hpp>
#include <CNAUI/scene/control/TreeItem.hpp>
#include <CNAUI/scene/control/TreeView.hpp>
#include <CNAUI/scene/layout/BorderPane.hpp>
#include <CNAUI/scene/layout/StackPane.hpp>
#include <CNAUI/scene/layout/VBox.hpp>
#include <CNAUI/stage/Stage.hpp>

#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::control;

class Samples final : public application::Application
{
    /// What a page writes to and owns. Once another page is shown, what its handlers still say is dropped, so that an animation
    /// stopped as its page leaves does not write into the log of the next page.
    class PageContext final : public samples::Context
    {
    public:
        explicit PageContext(Samples& owner) : owner_(owner) {}
        void log(const std::string& line) override
        {
            if (live)
                owner_.write(line);
        }
        cnaui::stage::Stage& stage() override { return *owner_.stage_; }
        const application::Application& application() override { return owner_; }
        bool live = true;

    private:
        Samples& owner_;
    };

public:
    void start(stage::Stage& stage) override
    {
        stage_ = &stage;
        const auto& named = getParameters().getNamed();
        const auto& raw = getParameters().getRaw();
        const bool list = std::ranges::find(raw, "--list") != raw.end(), every = std::ranges::find(raw, "--all") != raw.end();
        if (list)
        {
            for (const auto& sample : samples::all())
                std::printf("%s.%s\n", sample.package.c_str(), sample.name.c_str());
            return application::Platform::exit();
        }

        title_->setStyle("-fx-font-size: 18px; -fx-font-weight: bold;");
        description_->setWrapText(true);
        auto heading = std::make_shared<layout::VBox>(4, title_, description_);
        heading->setPadding(geometry::Insets(10, 12, 6, 12));
        content_->setPadding(geometry::Insets(12));
        auto scroll = std::make_shared<ScrollPane>(content_);
        scroll->setFitToWidth(true);
        log_->setPrefHeight(130);
        auto page = std::make_shared<layout::BorderPane>(scroll, heading, nullptr, log_, nullptr);

        // The tree of packages and classes.
        auto root = std::make_shared<TreeItem<std::string>>("JavaFX");
        std::map<std::string, std::shared_ptr<TreeItem<std::string>>> packages;
        // The packages in alphabetical order, the pages of a package in the order of their files.
        std::vector<std::size_t> order(samples::all().size());
        for (std::size_t i = 0; i < order.size(); ++i)
            order[i] = i;
        std::ranges::stable_sort(order, {}, [](std::size_t i) { return samples::all()[i].package; });
        for (const std::size_t i : order)
        {
            const auto& sample = samples::all()[i];
            auto& package = packages[sample.package];
            if (!package)
            {
                package = std::make_shared<TreeItem<std::string>>(sample.package);
                package->setExpanded(true);
                root->getChildren().add(package);
            }
            auto item = std::make_shared<TreeItem<std::string>>(sample.name);
            pages_[item.get()] = i;
            package->getChildren().add(item);
        }
        root->setExpanded(true);
        tree_->setRoot(root);
        tree_->setShowRoot(false);
        tree_->getSelectionModel()->selectedItemProperty().addListener([this](const auto&, const auto&, const auto& item) {
            if (const auto found = pages_.find(item.get()); found != pages_.end())
                show(found->second);
        });

        auto split = std::make_shared<SplitPane>(tree_, page);
        split->setDividerPositions(0.27);
        stage.setTitle("CNAUI samples");
        stage.setScene(std::make_shared<Scene>(split, 1000, 720));
        stage.show();

        if (every)
            return showAll();
        // The page asked for, or the first in the tree.
        const auto wanted = named.find("page");
        std::shared_ptr<TreeItem<std::string>> first;
        for (const auto& package : tree_->getRoot()->getChildren())
            for (const auto& item : package->getChildren())
                if (wanted != named.end() ? samples::all()[pages_.at(item.get())].name == wanted->second && !first : !first)
                    first = item;
        if (first)
            tree_->getSelectionModel()->select(first);
    }

    void write(const std::string& line)
    {
        log_->getItems().add(line);
        log_->scrollTo(log_->getItems().size() - 1);
        if (quiet_)
            return;
        std::printf("  %s\n", line.c_str());
        std::fflush(stdout);
    }
private:
    /// Every page in turn, three frames each; a page that throws is a failure.
    class Walker final : public animation::AnimationTimer
    {
    public:
        explicit Walker(Samples& owner) : owner_(owner) {}
        void handle(long long) override
        {
            if (++frames_ % 3 != 1)
                return;
            if (next_ == samples::all().size())
            {
                std::printf("pages %zu, failures %d\n", samples::all().size(), owner_.failures_);
                std::fflush(stdout);
                stop();
                application::Platform::exit();
                return;
            }
            owner_.show(next_++);
        }

    private:
        Samples& owner_;
        std::size_t next_ = 0;
        long long frames_ = 0;
    };

    void showAll()
    {
        quiet_ = false;
        walker_ = std::make_unique<Walker>(*this);
        walker_->start();
    }

    std::shared_ptr<TreeItem<std::string>> findItem(const TreeItem<std::string>* wanted) const
    {
        for (const auto& package : tree_->getRoot()->getChildren())
            for (const auto& item : package->getChildren())
                if (item.get() == wanted)
                    return item;
        return nullptr;
    }

    void show(std::size_t index)
    {
        const auto& sample = samples::all()[index];
        title_->setText(sample.package + "." + sample.name);
        description_->setText(sample.description);
        log_->getItems().clear();
        if (!quiet_)
            std::printf("%s.%s\n", sample.package.c_str(), sample.name.c_str());
        if (page_)
            page_->live = false;
        // Kept as long as the program runs: a dialog of a page may outlive the page, and its handlers refer to the context.
        page_ = contexts_.emplace_back(std::make_shared<PageContext>(*this));
        try
        {
            content_->getChildren().setAll(sample.build(*page_));
        }
        catch (const std::exception& problem)
        {
            ++failures_;
            content_->getChildren().setAll(std::make_shared<Label>(std::string("This page failed: ") + problem.what()));
            std::printf("FAILED %s.%s: %s\n", sample.package.c_str(), sample.name.c_str(), problem.what());
            std::fflush(stdout);
        }
    }

    stage::Stage* stage_ = nullptr;
    std::shared_ptr<TreeView<std::string>> tree_ = std::make_shared<TreeView<std::string>>();
    std::shared_ptr<Label> title_ = std::make_shared<Label>(), description_ = std::make_shared<Label>();
    std::shared_ptr<layout::StackPane> content_ = std::make_shared<layout::StackPane>();
    std::shared_ptr<ListView<std::string>> log_ = std::make_shared<ListView<std::string>>();
    std::map<const TreeItem<std::string>*, std::size_t> pages_;
    std::unique_ptr<Walker> walker_;
    std::shared_ptr<PageContext> page_;
    std::vector<std::shared_ptr<PageContext>> contexts_;
    int failures_ = 0;
    bool quiet_ = true;
};

int main(int argc, char** argv) { return application::Application::launch<Samples>(argc, argv); }
