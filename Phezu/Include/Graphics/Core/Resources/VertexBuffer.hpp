// Copyright (c) 2026 Phezu
// Licensed under the MIT License

#pragma once

#include "Graphics/Core/Graphics.hpp"

namespace Phezu {

	class IVertexBuffer {
	public:
		virtual void Init(const void* vertices, size_t bufferSize, BufferType bufferType) = 0;
		virtual void Resize(const void* vertices, size_t bufferSize) = 0;
		virtual void Bind() = 0;
		virtual void Destroy() = 0;
	};
}
