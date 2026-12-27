//
// Created by Admin on 26/12/2026.
//

#include "engine/engine.hpp"

#include <iostream>
#include <format>

#include "ecs/scene_manager.hpp"
#include "graphics/renderer.hpp"
#include "platform/window.hpp"
#include "platform/input.hpp"
#include "platform/time.hpp"
#include "ecs/scene_registry.hpp"

#include <stdexcept>

namespace {
    using namespace cppengine;

    bool initialised = false;

    void initialise(int width, int height, std::string_view title) {
        if (!initialised) {
            Window::getInstance().initialise();
            Window::getInstance().createWindow(width, height, title);
            Input::getInstance().initialise();
            Renderer::getInstance().initialise();
            SceneManager::getInstance().initialise();
            initialised = true;
        }
    }

    void shutdown() {
        if (initialised) {
            SceneManager::getInstance().shutdown();
            Renderer::getInstance().shutdown();
            Input::getInstance().shutdown();
            Window::getInstance().closeWindow();
            Window::getInstance().shutdown();
            initialised = false;
        }

    }

    void run() {
        while (!Window::getInstance().windowShouldClose()) {

            switch (SceneManager::getInstance().getState()) {
                case SceneState::LOAD:
                    SceneManager::getInstance().load();
                    Time::getInstance().reset();
                    break;
                case SceneState::INIT:
                    SceneManager::getInstance().init();
                    break;
                case SceneState::UPDATE:
                    Input::getInstance().beginFrame();
                    Window::getInstance().beginFrame();
                    Input::getInstance().getInputs();
                    SceneManager::getInstance().update();
                    Renderer::getInstance().draw();
                    Window::getInstance().endFrame();
                    Input::getInstance().endFrame();
                    Time::getInstance().advance();
                    break;
                case SceneState::TEARDOWN:
                    SceneManager::getInstance().dispose();
                    break;
                case SceneState::UNLOAD:
                    SceneManager::getInstance().unload();
                    break;

                case SceneState::STARTUP:
                    break;
            }

        }
    }

    void guardInitialisedRun() {
        if (!initialised) {
            throw std::logic_error("should not run without initialising the engine");
        }
    }

    void run(std::string_view levelName) {
        guardInitialisedRun();
        SceneManager::getInstance().loadLevel(levelName);
        run();
    }

    void run(std::uint64_t levelId) {
        guardInitialisedRun();
        SceneManager::getInstance().loadLevel(levelId);
        run();

    }

    int handleException(std::exception const &e) {
        std::cerr << std::format("Engine run failure due to {}", e.what()) << std::endl;
        return 1;
    }
}

namespace cppengine {

    void Engine::setDefaultLevel(std::string_view levelName) {
        SceneRegistry::setDefaultLevel(levelName);
    }

    void Engine::setDefaultLevel(std::uint64_t levelId) {
        SceneRegistry::setDefaultLevel(levelId);
    }

    void Engine::registerLevels(std::string_view registryFileName) {
        throw std::logic_error("registering levels via a registry file currently not implemented");
    }

    void Engine::initialise(int width, int height, std::string_view title) {
        ::initialise(width, height, title);
    }

    int Engine::run() {
        try {
            auto descriptor = SceneRegistry::getDefaultDescriptor();
            if (descriptor == nullptr) {
                throw std::invalid_argument("no default level registered");
            }

            ::run(descriptor->getLevelId());
        } catch (std::exception const &e) {
            return handleException(e);
        }

        return 0;
    }

    int Engine::run(std::string_view levelName) {
        try {
            ::run(levelName);
        } catch (std::exception const &e) {
            return handleException(e);
        }

        return 0;
    }

    int Engine::run(std::uint64_t levelId) {
        try {
            ::run(levelId);
        } catch (std::exception const &e) {
            return handleException(e);
        }

        return 0;
    }

    void Engine::shutdown() {
        ::shutdown();
    }
}
