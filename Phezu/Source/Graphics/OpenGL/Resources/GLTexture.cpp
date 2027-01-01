#include "Core/Defs/Assert.hpp"
#include "Core/Platform.hpp"
#include "Graphics/OpenGL/Resources/GLTexture.hpp"

namespace Phezu {

	GLint GetGLWrapMode(TextureWrapMode wrapMode) {
		switch (wrapMode) {
			case TextureWrapMode::Repeat:
				return GL_REPEAT;
			case TextureWrapMode::MirroredRepeat:
				return GL_MIRRORED_REPEAT;
			case TextureWrapMode::ClampToEdge:
				return GL_CLAMP_TO_EDGE;
			default: {
				PZ_ASSERT(false, "Unknown TextureWrapMode.\n")
				return 0;
			}
		}
	}

	GLint GetGLFilterMode(TextureFilteringMode filteringMode) {
		switch (filteringMode) {
			case TextureFilteringMode::Point:
				return GL_NEAREST;
			case TextureFilteringMode::Bilinear:
				return GL_LINEAR;
			default: {
				PZ_ASSERT(false, "Unknown TextureFilteringMode.\n")
				return 0;
			}
		}
	}


	void Phezu::GLTexture::Init(unsigned char* data, unsigned int width, unsigned int height, SamplerDesc settings) {
		glGenTextures(1, &m_Texture);
		glBindTexture(GL_TEXTURE_2D, m_Texture);

		GLint wrapMode = GetGLWrapMode(settings.WrapMode);
		GLint filteringMode = GetGLFilterMode(settings.FilteringMode);

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapMode);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapMode);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filteringMode);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filteringMode);

		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);

		m_Size = width * height * sizeof(unsigned char) * 4;
	}

	void GLTexture::Bind(uint8_t unitIndex) {
		glActiveTexture(GL_TEXTURE0 + unitIndex);
		glBindTexture(GL_TEXTURE_2D, m_Texture);
	}

	void GLTexture::UpdateRegion(unsigned char* contiguousData, unsigned int x, unsigned int y, unsigned int width, unsigned int height) {
#ifdef PZ_DEBUG
		GLint bound = 0;
		glGetIntegerv(GL_TEXTURE_BINDING_2D, &bound);
		PZ_ASSERT(bound == m_Texture, "Updating region on an unbound texture\n");
#endif
		glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, width, height, GL_RGBA, GL_UNSIGNED_BYTE, contiguousData);
	}

	void GLTexture::Resize(unsigned char* data, unsigned int width, unsigned int height) {
#ifdef PZ_DEBUG
		GLint bound = 0;
		glGetIntegerv(GL_TEXTURE_BINDING_2D, &bound);
		PZ_ASSERT(bound == m_Texture, "Resizing an unbound texture\n");
#endif
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);

		m_Size = width * height * sizeof(unsigned char) * 4;
	}

	std::vector<unsigned char> GLTexture::GetPixelData() {
		std::vector<unsigned char> pixels;

#if defined(PZ_PLATFORM_WEB)
		PZ_ASSERT(false, "Reading pixel data from texture is not supported in OpenGL ES.\n")
#else
		pixels.resize(m_Size);

		glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
#endif

		return pixels;
	}

	void GLTexture::Destroy() {
		glDeleteTextures(1, &m_Texture);
	}

	ResourceNativePtr GLTexture::GetNativePtr() {
		return { static_cast<uint64_t>(m_Texture) };
	}

}