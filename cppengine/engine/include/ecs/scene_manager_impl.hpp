//
// Created by zyiu on 3/11/2026.
//

#ifndef CPPGAME_SCENE_MANAGER_IMPL_HPP
#define CPPGAME_SCENE_MANAGER_IMPL_HPP

#include "memory/object_handle.hpp"
#include "scene.hpp"

namespace cppengine {
  template<typename T, typename... Rest>
  std::vector<std::tuple<ObjectHandle<T>, ObjectHandle<Rest>...>> SceneManager::getAllComponentSets() const {
    return currentScene->template getAllComponentSets<T, Rest...>();
  }
}

#endif //CPPGAME_SCENE_MANAGER_IMPL_HPP