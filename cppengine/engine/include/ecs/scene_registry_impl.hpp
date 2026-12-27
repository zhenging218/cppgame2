//
// Created by Admin on 26/12/2026.
//

#ifndef CPPGAME_SCENE_REGISTER_IMPL_HPP
#define CPPGAME_SCENE_REGISTER_IMPL_HPP

namespace cppengine {
    template<typename T, typename... Args> requires SceneRegistryType<T, Args...>
    void SceneRegistry::registerLevel(std::string_view levelName, std::uint64_t levelId, Args &&... args) {

    }
}

#endif //CPPGAME_SCENE_REGISTER_IMPL_HPP