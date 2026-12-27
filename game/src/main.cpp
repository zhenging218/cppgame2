#include "test_level.hpp"
#include "engine/engine.hpp"

namespace {
	using namespace cppengine;
	using namespace cppgame;

	int run() {
		Engine::registerLevel<TestLevel>("Test Level", 0);

		Engine::initialise(800, 600, "test window");

		int termCode = Engine::run(0);

		Engine::shutdown();

		return termCode;
	}
}

int main() {
	return run();
}