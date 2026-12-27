//
// Created by zyiu on 3/11/2026.
//

#ifndef CPPGAME_SCENE_MANAGER_HPP
#define CPPGAME_SCENE_MANAGER_HPP

#include <vector>
#include <cstdint>
#include <string_view>
#include <tuple>

#include "ecs/enum_scene_state.hpp"
#include "memory/object_handle.hpp"

namespace cppengine {

  class ComponentManager;
  class TransformManager;

  class Scene;

  class CycleGenerator;
  class IdGenerator;

  class SceneDescriptor;

  template <typename T>
  class ObjectHandle;

  class SceneManager {
  private:

    ObjectHandle<CycleGenerator> cycleGenerator;
    ObjectHandle<IdGenerator> idGenerator;
    ObjectHandle<ComponentManager> componentManager;
    ObjectHandle<TransformManager> transformManager;

    SceneState state;
    ObjectHandle<Scene> currentScene;
    ObjectHandle<const SceneDescriptor> currentLevel;
    ObjectHandle<const SceneDescriptor> nextLevel;

    SceneManager();

  public:

    void initialise();
    void shutdown();

    void load();
    void init();
    void update();
    void dispose();
    void unload();

    void loadLevel(std::string_view levelName);
    void loadLevel(std::uint64_t levelId);

    [[nodiscard]] SceneState getState() const;

    static SceneManager& getInstance();

    template <typename T, typename ... Rest>
    [[nodiscard]] std::vector<std::tuple<ObjectHandle<T>, ObjectHandle<Rest>...>> getAllComponentSets() const;
  };
}

#include "scene_manager_impl.hpp"

#endif //CPPGAME_SCENE_MANAGER_HPP