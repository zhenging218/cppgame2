//
// Created by zyiu on 3/11/2026.
//

#include "ecs/scene_manager.hpp"
#include "memory/object_handle.hpp"
#include "ecs/transform_manager.hpp"
#include "ecs/scene_setup.hpp"
#include "ecs/scene_descriptor.hpp"

namespace {
  using namespace cppengine;

  struct FromOneIdGenerator : public IdGenerator {
    std::uint64_t id = 0;

    [[nodiscard]] std::uint64_t unidentified() const override {
      return 0;
    }

    [[nodiscard]] std::uint64_t next() override {
      return ++id;
    }

    [[nodiscard]] std::uint64_t curr() override {
      return id;
    }
  };

  struct FromOneCycleGenerator : public CycleGenerator {

    std::uint64_t cycle = 0;

    [[nodiscard]] std::uint64_t next() override {
      return ++cycle;
    }

    [[nodiscard]] std::uint64_t curr() override {
      return cycle;
    }
  };
}

namespace cppengine {

  void SceneManager::load() {
    auto nextScene = createHandle<Scene>(
      transformManager,
      componentManager,
      idGenerator,
      cycleGenerator);

    auto descriptor = std::exchange(nextLevel, nullptr);
    auto target = descriptor->createSetup();
      target->scene = &(*nextScene);
      target->setup();
      currentScene = nextScene;
      currentLevel = descriptor;
      ++state;
  }

  void SceneManager::init() {
    currentScene->init();
    ++state;
  }

  void SceneManager::update() {
    currentScene->update();
  }

  void SceneManager::dispose() {
    currentScene->dispose();
    ++state;
  }

  void SceneManager::unload() {
    currentScene = nullptr;
    ++state;
  }

  void SceneManager::loadLevel(std::string_view levelName) {
    if (state == SceneState::STARTUP || state == SceneState::UPDATE) {
      nextLevel = SceneRegistry::getDescriptor(levelName);
      if (nextLevel == nullptr) {
        throw std::invalid_argument(std::format("unable to get descriptor of unknown level {}", levelName));
      }
      ++state;
    } else {
      throw std::logic_error("shouldn't be registering a level to load outside of STARTUP or UPDATE");
    }
  }

  void SceneManager::loadLevel(std::uint64_t levelId) {
    if (state == SceneState::STARTUP || state == SceneState::UPDATE) {
      nextLevel = SceneRegistry::getDescriptor(levelId);
      if (nextLevel == nullptr) {
        throw std::invalid_argument(std::format("unable to get descriptor of unknown level with id {}", levelId));
      }
      ++state;
    } else {
      throw std::logic_error("shouldn't be registering a level to load outside of STARTUP or UPDATE");
    }
  }

  SceneManager::SceneManager()
  : cycleGenerator(createHandle<FromOneCycleGenerator>()),
    idGenerator(createHandle<FromOneIdGenerator>()),
    componentManager(createHandle<ComponentManager>()),
    transformManager(createHandle<TransformManager>()),
    state(SceneState::STARTUP) {

  }

  SceneState SceneManager::getState() const {
    return state;
  }

  SceneManager &SceneManager::getInstance() {
    static SceneManager instance;
    return instance;
  }

  void SceneManager::initialise() {
    loadLevel(SceneRegistry::getDefaultDescriptor()->getLevelId());
  }

  void SceneManager::shutdown() {
    switch (state) {
      case SceneState::STARTUP:
      case SceneState::UNLOAD:
      case SceneState::LOAD:
        break;
      case SceneState::INIT:
      case SceneState::UPDATE:
      case SceneState::TEARDOWN:
        if (currentScene != nullptr) {
          currentScene->dispose();
        }
        break;
    }

    currentLevel = nullptr;
    nextLevel = nullptr;
    currentScene = nullptr;
    state = SceneState::STARTUP;
  }
}
