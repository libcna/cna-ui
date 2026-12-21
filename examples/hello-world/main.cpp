// SPDX-License-Identifier: MIT
// The smallest CNAUI application: a window with a text in its middle.
#include <CNAUI/application/Application.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/layout/StackPane.hpp>

using namespace cnaui;

class HelloWorld : public application::Application
{
public:
    void start(stage::Stage& stage) override
    {
        auto label = std::make_shared<scene::control::Label>("Hello, World!");
        stage.setScene(std::make_shared<scene::Scene>(std::make_shared<scene::layout::StackPane>(label), 320, 200));
        stage.setTitle("Hello World");
        stage.show();
    }
};

int main(int argc, char** argv) { return application::Application::launch<HelloWorld>(argc, argv); }
