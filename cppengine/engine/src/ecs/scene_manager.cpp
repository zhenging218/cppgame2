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
    auto next = createHandle<Scene>(
      transformManager,
      componentManager,
      idGenerator,
      cycleGenerator);

    auto descriptor = std::exchange(nextScene, nullptr);
    auto target = descriptor->createSetup();
    target->scene = &(*next);
    target->setup();
    scene = next;
    ++state;
  }

  void SceneManager::init() {
    scene->init();
    ++state;
  }

  void SceneManager::update() {
    scene->update();
  }

  void SceneManager::dispose() {
    scene->dispose();
    ++state;
  }

  void SceneManager::unload() {
    scene = nullptr;
    ++state;
  }

  void SceneManager::loadLevel(std::string_view levelName) {
    if (state == SceneState::STARTUP || state == SceneState::UPDATE) {
      nextScene = SceneRegistry::getSetup(levelName);
      ++state;
    } else {
      throw std::logic_error("shouldn't be registering a level to load outside of STARTUP or UPDATE");
    }
  }

  void SceneManager::loadLevel(std::uint64_t levelId) {
    if (state == SceneState::STARTUP || state == SceneState::UPDATE) {
      nextScene = SceneRegistry::getSetup(levelId);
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
    // todo: load the registered entry level from the scene registry
    //       once that is done, initialise should bring state to load
    //       so that the first level will be loaded when load() is called

    // call loadLevel using the indicated first level in the scene registry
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
        if (scene != nullptr) {
          scene->dispose();
        }
        break;
    }

    nextScene = nullptr;
    scene = nullptr;
    state = SceneState::STARTUP;
  }
}
