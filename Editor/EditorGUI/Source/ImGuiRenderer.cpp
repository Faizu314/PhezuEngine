#include <vector>
#include "ImGuiRenderer.hpp"
#include "Core/Window.hpp"
#include "Graphics/Core/GraphicsAPI.hpp"
#include "Graphics/Core/Resources/Texture.hpp"
#include "Graphics/Core/Resources/Shader.hpp"
#include "Graphics/Core/Resources/VertexBuffer.hpp"
#include "Graphics/Core/Resources/IndexBuffer.hpp"
#include "Graphics/Core/Resources/VertexArray.hpp"
#include "imgui.h"

namespace Editor {

	static Phezu::IPlatform* s_Platform;
	static Phezu::IGraphicsAPI* s_Api;
	static std::vector<Phezu::ITexture*> s_Textures;
	static Phezu::IShader* s_Shader;
	static Phezu::IVertexArray* s_Vao;
	static Phezu::IVertexBuffer* s_Vbo;
	static Phezu::IIndexBuffer* s_Ebo;

	void Init(Phezu::IPlatform* platform) {
		s_Platform = platform;
		s_Api = s_Platform->GetGraphicsApi();

		IMGUI_CHECKVERSION();
		PZ_ASSERT(sizeof(ImDrawIdx) == sizeof(unsigned int), "Phezu expects 32 bit indices\n");

		ImGui::CreateContext();

		ImGuiIO& io = ImGui::GetIO();

		io.BackendPlatformUserData = platform;
		io.BackendPlatformName = "Phezu Backend";
		io.BackendFlags = ImGuiBackendFlags_RendererHasTextures | ImGuiBackendFlags_HasMouseCursors;

		const std::string vert = R"(#version 300 es

			layout (location = 0) in vec2 pos;
			layout (location = 1) in vec2 texCoord;
			layout (location = 2) in vec4 inColor;
	
			uniform mat3 projection;

			out vec2 uv;
			out vec4 color;

			void main() {
				vec3 screenPos = projection * vec3(pos.xy, 1.0);

				uv = texCoord;
				color = inColor;
				gl_Position = vec4(screenPos.xy, 0.0, 1.0);
			}
		)";

		const std::string frag = R"(#version 300 es
			precision highp float;

			in vec2 uv;
			in vec4 color;

			out vec4 FragColor;

			uniform sampler2D mainTex;

			void main() {
				FragColor = texture(mainTex, uv) * color;
			}
		)";

		s_Shader = s_Api->CreateShader(vert, frag, { { Phezu::VertexSemantic::Position, 0 },{ Phezu::VertexSemantic::TexCoord0, 1 },{ Phezu::VertexSemantic::Color, 2 } });
		s_Shader->SetInt("mainTex", 0);

		s_Vbo = s_Api->CreateVertexBuffer(nullptr, 1024, Phezu::BufferType::Dynamic);
		s_Ebo = s_Api->CreateIndexBuffer(nullptr, 1024, Phezu::BufferType::Dynamic);
		s_Vao = s_Api->CreateVertexArray();

		Phezu::VertexLayout layout;
		layout.Push({ Phezu::VertexSemantic::Position, Phezu::VertexAttributeType::Float, Phezu::VertexAttributeCount::Two, false });
		layout.Push({ Phezu::VertexSemantic::TexCoord0, Phezu::VertexAttributeType::Float, Phezu::VertexAttributeCount::Two, false });
		layout.Push({ Phezu::VertexSemantic::Color, Phezu::VertexAttributeType::UByte, Phezu::VertexAttributeCount::Four, true });
		layout.ComputeLayout();

		s_Vao->LinkVertexBuffer(s_Vbo);
		s_Vao->LinkIndexBuffer(s_Ebo);
		s_Vao->ApplyLayout(layout, s_Shader);
	}

	void SetupRendererStateForImGui(ImDrawData* drawData, int frameBufferWidth, int frameBufferHeight) {
		Phezu::BlendEquation color = { Phezu::BlendFactor::SrcAlpha, Phezu::BlendOperation::Add, Phezu::BlendFactor::InvSrcAlpha };
		Phezu::BlendEquation alpha = { Phezu::BlendFactor::One, Phezu::BlendOperation::Add, Phezu::BlendFactor::InvSrcAlpha };

		s_Api->SetPipelineState({ { true, color, alpha }, false, false });
		s_Api->SetRenderTarget(nullptr);
		s_Api->SetViewport(0, 0, frameBufferWidth, frameBufferHeight);
		s_Api->ClearFrame(Phezu::Color::Black);

		s_Api->SetPipelineState({ { true, color, alpha }, false, true });

		s_Vao->Bind();
		s_Shader->Bind();

		float L = drawData->DisplayPos.x;
		float R = drawData->DisplayPos.x + drawData->DisplaySize.x;
		float T = drawData->DisplayPos.y;
		float B = drawData->DisplayPos.y + drawData->DisplaySize.y;
		Phezu::Mat3x3 projection;
		Phezu::Vector2 translation((R + L) / (L - R), (T + B) / (B - T));
		Phezu::Vector2 scaling(2.0f / (R - L), 2.0f / (T - B));
		projection.SetTranslation(translation);
		projection.SetScaling(scaling);

		s_Shader->SetMat3("projection", projection);
	}

	void ExecuteImGuiTextureCommand(ImTextureData* tex) {
		if (tex->Status == ImTextureStatus_WantCreate) {
			PZ_ASSERT(tex->TexID == ImTextureID_Invalid && tex->BackendUserData == nullptr, "Creating imgui texture twice\n");
			PZ_ASSERT(tex->Format == ImTextureFormat_RGBA32, "Unexpected texture format\n");

			Phezu::SamplerDesc desc = { Phezu::TextureWrapMode::ClampToEdge, Phezu::TextureFilteringMode::Bilinear };

			Phezu::ITexture* phTex = s_Api->CreateTexture((unsigned char*)(tex->GetPixels()), tex->Width, tex->Height, desc);
			s_Textures.push_back(phTex);

			tex->SetTexID((ImTextureID)(intptr_t)phTex);
			tex->SetStatus(ImTextureStatus_OK);
		}
		else if (tex->Status == ImTextureStatus_WantUpdates) {
			Phezu::ITexture* phTex = nullptr;

			for (Phezu::ITexture* t : s_Textures) {
				if (t == (Phezu::ITexture*)tex->TexID)
					phTex = t;
			}

			PZ_ASSERT(phTex != nullptr, "Texture does not exist in editor renderer\n");

			phTex->Bind(0);

			for (ImTextureRect& r : tex->Updates) {
				const int bytesPerRow = r.w * tex->BytesPerPixel;
				Phezu::Buffer buffer;
				buffer.Create(r.h * bytesPerRow);
				for (int y = 0; y < r.h; y++)
					buffer.Write(tex->GetPixelsAt(r.x, r.y + y), bytesPerRow, y * bytesPerRow);

				unsigned char* out_p = (unsigned char*)buffer.GetData();
				phTex->UpdateRegion(out_p, r.x, r.y, r.w, r.h);
				buffer.Destroy();
			}

			tex->SetStatus(ImTextureStatus_OK);
		}
		else if (tex->Status == ImTextureStatus_WantDestroy && tex->UnusedFrames > 0) {
			Phezu::ITexture* phTex = nullptr;

			for (Phezu::ITexture* t : s_Textures) {
				if (t == (Phezu::ITexture*)tex->TexID)
					phTex = t;
			}

			PZ_ASSERT(phTex != nullptr, "Texture does not exist in editor renderer\n");

			s_Textures.erase(std::remove(s_Textures.begin(), s_Textures.end(), phTex), s_Textures.end());

			phTex->Destroy();

			delete phTex;

			tex->SetTexID(ImTextureID_Invalid);
			tex->SetStatus(ImTextureStatus_Destroyed);
		}
	}

	void RenderImGuiCommands(ImDrawData* draw_data) {
		int fb_width = (int)(draw_data->DisplaySize.x * draw_data->FramebufferScale.x + 0.5f);
		int fb_height = (int)(draw_data->DisplaySize.y * draw_data->FramebufferScale.y + 0.5f);
		if (fb_width <= 0 || fb_height <= 0)
			return;

		if (draw_data->Textures != nullptr)
			for (ImTextureData* tex : *draw_data->Textures)
				if (tex->Status != ImTextureStatus_OK)
					ExecuteImGuiTextureCommand(tex);

		SetupRendererStateForImGui(draw_data, fb_width, fb_height);

		ImVec2 clip_off = draw_data->DisplayPos;         // (0,0) unless using multi-viewports
		ImVec2 clip_scale = draw_data->FramebufferScale; // (1,1) unless using retina display which are often (2,2)

		for (const ImDrawList* draw_list : draw_data->CmdLists)
		{
			const int vtx_buffer_size = draw_list->VtxBuffer.Size * (int)sizeof(ImDrawVert);
			const int idx_buffer_size = draw_list->IdxBuffer.Size * (int)sizeof(ImDrawIdx);

			s_Vbo->Resize(draw_list->VtxBuffer.Data, vtx_buffer_size);
			s_Ebo->Resize(draw_list->IdxBuffer.Data, idx_buffer_size);

			for (int cmd_i = 0; cmd_i < draw_list->CmdBuffer.Size; cmd_i++)
			{
				const ImDrawCmd* pcmd = &draw_list->CmdBuffer[cmd_i];
				PZ_ASSERT(pcmd->UserCallback == nullptr, "My understanding is that this should always be null.\n");

				// Project scissor/clipping rectangles into framebuffer space
				ImVec2 clip_min((pcmd->ClipRect.x - clip_off.x) * clip_scale.x, (pcmd->ClipRect.y - clip_off.y) * clip_scale.y);
				ImVec2 clip_max((pcmd->ClipRect.z - clip_off.x) * clip_scale.x, (pcmd->ClipRect.w - clip_off.y) * clip_scale.y);
				if (clip_max.x <= clip_min.x || clip_max.y <= clip_min.y)
					continue;

				s_Api->SetScissorRect((int)clip_min.x, (int)((float)fb_height - clip_max.y), (int)(clip_max.x - clip_min.x), (int)(clip_max.y - clip_min.y));

				Phezu::ITexture* phTex = nullptr;

				for (Phezu::ITexture* t : s_Textures) {
					if (t == (Phezu::ITexture*)pcmd->GetTexID())
						phTex = t;
				}

				PZ_ASSERT(phTex != nullptr, "Texture does not exist in editor renderer\n");
				
				phTex->Bind(0);

				s_Api->RenderTriangles(pcmd->ElemCount, pcmd->IdxOffset);
			}
		}
	}

	void Update(float deltaTime) {
		ImGuiIO& io = ImGui::GetIO();
		io.DeltaTime = deltaTime;
		io.DisplaySize = ImVec2(s_Platform->GetWindow()->GetWidth(), s_Platform->GetWindow()->GetHeight());

		ImGui::NewFrame();

		ImGui::ShowDemoWindow();

		ImGui::Render();

		ImDrawData* commands = ImGui::GetDrawData();

		RenderImGuiCommands(commands);
	}

	void Destroy() {
		ImGui::DestroyContext();

		s_Platform = nullptr;
		s_Api = nullptr;

		for (Phezu::ITexture* tex : s_Textures) {
			tex->Destroy();
			delete tex;
		}
		s_Textures.clear();

		s_Shader->Destroy();
		delete s_Shader;
		s_Shader = nullptr;

		s_Vao->Destroy();
		delete s_Vao;
		s_Vao = nullptr;

		s_Vbo->Destroy();
		delete s_Vbo;
		s_Vbo = nullptr;

		s_Ebo->Destroy();
		delete s_Ebo;
		s_Ebo = nullptr;
	}
}
