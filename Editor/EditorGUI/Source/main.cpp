#include "Phezu.hpp"
#include "ImGuiRenderer.hpp"

#if defined(PZ_PLATFORM_WINDOWS)

#include <windows.h>

int WINAPI WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPSTR lpCmdLine, _In_ int nCmdShow) {
    Phezu::IPlatform* platform = Phezu::CreatePlatform();

    platform->Init({ "Phezu Editor", 800, 600, 1 });
     
    Editor::Init(platform);

    bool running = true;
    float deltaTime = static_cast<float>(1.0 / 60.0);

    while (running) {
        platform->PollEvents();

        const Phezu::InputData& input = platform->GetInput();

        Editor::Update(deltaTime);

        platform->Update();
        platform->Wait(deltaTime);
    }

    Editor::Destroy();

    return 0;
}

#endif