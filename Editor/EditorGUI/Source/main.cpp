#include "Phezu.hpp"
#include "Graphics/Core/GraphicsAPI.hpp"

#if defined(PZ_PLATFORM_WINDOWS)

#include <windows.h>

int WINAPI WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPSTR lpCmdLine, _In_ int nCmdShow) {
    Phezu::IPlatform* platform = Phezu::CreatePlatform();

    platform->Init({ "Phezu Editor", 800, 600 });

    Phezu::IGraphicsAPI* api = platform->GetGraphicsApi();

    bool running = true;

    while (running) {
        platform->PollEvents();

        const Phezu::InputData& input = platform->GetInput();

        if (input.A)
            Phezu::Log("A");

        // Render ImGui

        platform->Update();
        platform->Wait(static_cast<float>(1.0 / 60.0));
    }


    return 0;
}

#endif