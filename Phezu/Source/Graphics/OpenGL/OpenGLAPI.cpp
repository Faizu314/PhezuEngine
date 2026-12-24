#if defined(PZ_PLATFORM_WINDOWS)
	#include "glad/glad.h"
#elif defined(PZ_PLATFORM_WEB)
	#include <GLES3/gl3.h>
#endif

#include "Graphics/OpenGL/OpenGLAPI.hpp"
#include "Graphics/OpenGL/Resources/GLVertexBuffer.hpp"
#include "Graphics/OpenGL/Resources/GLIndexBuffer.hpp"
#include "Graphics/OpenGL/Resources/GLVertexArray.hpp"
#include "Graphics/OpenGL/Resources/GLShader.hpp"
#include "Graphics/OpenGL/Resources/GLTexture.hpp"
#include "Graphics/OpenGL/Resources/GLFrameBuffer.hpp"
#include "Core/Defs/Assert.hpp"
#include "Core/Platform.hpp"

namespace Phezu {

	static PipelineState s_CurrentState;

	bool AreBlendEquationsEqual(BlendEquation a, BlendEquation b) {
		return a.Src == b.Src && a.Operation == b.Operation && a.Dst == b.Dst;
	}

	GLenum BlendFactorToGLenum(BlendFactor bf) {
		switch (bf) {
			case BlendFactor::Zero:
				return GL_ZERO;
			case BlendFactor::One:
				return GL_ONE;
			case BlendFactor::SrcColor:
				return GL_SRC_COLOR;
			case BlendFactor::InvSrcColor:
				return GL_ONE_MINUS_SRC_COLOR;
			case BlendFactor::DstColor:
				return GL_DST_COLOR;
			case BlendFactor::InvDstColor:
				return GL_ONE_MINUS_DST_COLOR;
			case BlendFactor::SrcAlpha:
				return GL_SRC_ALPHA;
			case BlendFactor::InvSrcAlpha:
				return GL_ONE_MINUS_SRC_ALPHA;
			case BlendFactor::DstAlpha:
				return GL_DST_ALPHA;
			case BlendFactor::InvDstAlpha:
				return GL_ONE_MINUS_DST_ALPHA;
			case BlendFactor::ConstColor:
				return GL_CONSTANT_COLOR;
			case BlendFactor::InvConstColor:
				return GL_ONE_MINUS_CONSTANT_COLOR;
			case BlendFactor::ConstAlpha:
				return GL_CONSTANT_ALPHA;
			case BlendFactor::InvConstAlpha:
				return GL_ONE_MINUS_CONSTANT_ALPHA;
			case BlendFactor::SrcAlphaSaturate:
				return GL_SRC_ALPHA_SATURATE;
			default: {
				PZ_ASSERT(false, "Unknown Blend Factor\n");
				return 0;
			}
		}
	}

	void OpenGLAPI::SetPipelineState(PipelineState state) {
		if (state.CullFace != s_CurrentState.CullFace) {
			if (state.CullFace)
				glEnable(GL_CULL_FACE);
			else
				glDisable(GL_CULL_FACE);
		}
		if (state.ScissorTest != s_CurrentState.ScissorTest) {
			if (state.ScissorTest)
				glEnable(GL_SCISSOR_TEST);
			else
				glDisable(GL_SCISSOR_TEST);
		}
		if (state.Blend.Enabled != s_CurrentState.Blend.Enabled) {
			if (state.Blend.Enabled)
				glEnable(GL_BLEND);
			else
				glDisable(GL_BLEND);
		}
		if (!state.Blend.Enabled) {
			s_CurrentState = state;
			return;
		}
		if (!AreBlendEquationsEqual(state.Blend.Color, s_CurrentState.Blend.Color) ||
			!AreBlendEquationsEqual(state.Blend.Alpha, s_CurrentState.Blend.Alpha)) {
			OpenGlBlendParams colorParams = GetBlendParams(state.Blend.Color);
			OpenGlBlendParams alphaParams = GetBlendParams(state.Blend.Alpha);

			glBlendEquationSeparate(colorParams.BlendEquation, alphaParams.BlendEquation);
			glBlendFuncSeparate(colorParams.SrcF, colorParams.DstF, alphaParams.SrcF, alphaParams.DstF);
		}

		s_CurrentState = state;
	}

	OpenGLAPI::OpenGlBlendParams OpenGLAPI::GetBlendParams(BlendEquation e) {
		OpenGlBlendParams params;

		if (e.Operation == BlendOperation::Min) {
			params.BlendEquation = GL_MIN;
			return params;
		}
		if (e.Operation == BlendOperation::Max) {
			params.BlendEquation = GL_MAX;
			return params;
		}
		else {
			if (e.Operation == BlendOperation::Add)
				params.BlendEquation = GL_FUNC_ADD;
			else if (e.Operation == BlendOperation::Subtract)
				params.BlendEquation = GL_FUNC_SUBTRACT;
			else if (e.Operation == BlendOperation::ReverseSubtract)
				params.BlendEquation = GL_FUNC_REVERSE_SUBTRACT;

			params.SrcF = BlendFactorToGLenum(e.Src);
			params.DstF = BlendFactorToGLenum(e.Dst);
			return params;
		}
	}

	void OpenGLAPI::RenderTriangles(unsigned int indicesCount, size_t firstIndex) {
		glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indicesCount), GL_UNSIGNED_INT, (void*)(firstIndex * sizeof(unsigned int)));
	}

	void OpenGLAPI::SetViewport(int x, int y, int width, int height) {
		glViewport(
			static_cast<GLint>(x),
			static_cast<GLint>(y),
			static_cast<GLint>(width),
			static_cast<GLint>(height)
		);
	}

	void OpenGLAPI::SetScissorRect(int x, int y, int width, int height) {
		glScissor(
			static_cast<GLint>(x),
			static_cast<GLint>(y),
			static_cast<GLint>(width),
			static_cast<GLint>(height)
		);
	}

	void OpenGLAPI::SetRenderTarget(IFrameBuffer* fbo) {
		if (fbo == nullptr) {
			glBindFramebuffer(GL_FRAMEBUFFER, 0);
		}
		else {
			fbo->Bind();
		}
	}

	void OpenGLAPI::ClearFrame(Color color) {
		GLfloat r = color.r / 255.0f;
		GLfloat g = color.g / 255.0f;
		GLfloat b = color.b / 255.0f;
		GLfloat a = color.a / 255.0f;

		glClearColor(r, g, b, a);
		glClear(GL_COLOR_BUFFER_BIT);
	}

	IShader* OpenGLAPI::CreateShader(const std::string& vert, const std::string& frag, const std::unordered_map<VertexSemantic, unsigned int>& vertInput) {
		IShader* shader = new GLShader();
		shader->Init(vert, frag, vertInput);
		return shader;
	}

	ITexture* OpenGLAPI::CreateTexture(unsigned char* data, unsigned int width, unsigned int height, SamplerDesc settings) {
		ITexture* texture = new GLTexture();
		texture->Init(data, width, height, settings);
		return texture;
	}

	IVertexBuffer* OpenGLAPI::CreateVertexBuffer(const void* vertices, size_t bufferSize, BufferType bufferType) {
		IVertexBuffer* buffer = new GLVertexBuffer();
		buffer->Init(vertices, bufferSize, bufferType);
		return buffer;
	}

	IIndexBuffer* OpenGLAPI::CreateIndexBuffer(const unsigned int* indices, size_t bufferSize, BufferType bufferType) {
		IIndexBuffer* buffer = new GLIndexBuffer();
		buffer->Init(indices, bufferSize, bufferType);
		return buffer;
	}

	IVertexArray* OpenGLAPI::CreateVertexArray() {
		IVertexArray* vertexArray = new GLVertexArray();
		vertexArray->Init();
		return vertexArray;
	}

	IFrameBuffer* OpenGLAPI::CreateFrameBuffer()
	{
		GLFrameBuffer* frameBuffer = new GLFrameBuffer();
		frameBuffer->Init();
		return frameBuffer;
	}
}