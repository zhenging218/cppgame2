//
// Created by zyiu on 3/11/2026.
//

#ifndef CPPGAME_SCENE_MANAGER_IMPL_HPP
#define CPPGAME_SCENE_MANAGER_IMPL_HPP

#include "scene_setup.hpp"
#include "scene.hpp"

namespace cppengine {
  template<typename T, typename... Rest>
  std::vector<std::tuple<ObjectHandle<T>, ObjectHandle<Rest>...>> SceneManager::getAllComponentSets() const {
    return scene->template getAllComponentSets<T, Rest...>();
  }

  template<typename T, typename... Args> requires SceneSetupType<T>
  void SceneManager::loadLevel(Args &&... args) {
    if (state == SceneState::STARTUP || state == SceneState::UPDATE) {
      nextScene = createHandle<T>(std::forward<Args>(args)...);
      ++state;
    } else {
      throw std::logic_error("shouldn't be registering a level to load outside of STARTUP or UPDATE");
    }
  }
}

#endif //CPPGAME_SCENE_MANAGER_IMPL_HPP