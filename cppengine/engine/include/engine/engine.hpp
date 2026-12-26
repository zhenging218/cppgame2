//
// Created by Admin on 26/12/2026.
//

#ifndef CPPGAME_ENGINE_HPP
#define CPPGAME_ENGINE_HPP

#include <string_view>
#include <cstdint>
#include "ecs/scene_setup.hpp"

namespace cppengine {

    struct EngineSettings;

    class Engine {
    private:
    public:

        Engine() = delete;
        Engine(Engine const &) = delete;
        Engine(Engine &&) noexcept = delete;
        Engine &operator=(Engine const &) = delete;
        Engine &operator=(Engine &&) noexcept = delete;
        ~Engine();

        template <typename T, typename ... Args> requires SceneSetupType<T> && std::is_constructible_v<T, std::decay_t<Args> const &...>
        static void registerLevel(std::string_view levelName, std::uint64_t levelId, Args &&... args);

        static void registerLevels(std::string_view registryFileName);

        static void initialise(int width, int height, std::string_view title);
        static void run(std::string_view levelName);
        static void run(std::uint64_t levelId);
        static void shutdown();
    };
}

#include "engine_impl.hpp"

#endif //CPPGAME_ENGINE_HPP