#pragma once

#include "Phezu.hpp"

namespace Editor {

	void Init(Phezu::IPlatform* platform);
	void Update(float deltaTime);
	void Destroy();
}