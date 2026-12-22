#include "Phezu.hpp"
#include "Application.hpp"

Phezu::Engine& engine = Phezu::CreateEngine();

Phezu::WindowArgs windowArgs{
    "PhezuRuntime",
    800,
    600,
    1
};

Phezu::EngineArgs engineArgs {
    {}
};

#if defined(PZ_PLATFORM_WEB)

extern "C"
{
    void Phezu_Init() {
        Phezu::IPlatform* platform = Phezu::CreatePlatform();
        platform->Init(windowArgs);

        engineArgs.AllPaths = {
            Phezu::Runtime::GetAssetsPath(),
            "",
            ""
        };

        engine.Init(engineArgs, platform);
    }

    void Phezu_StartSim() {
        engine.StartSim();
    }

    void Phezu_UpdateSim(float deltaTime) {
        engine.UpdateSim(deltaTime);
    }

    void Phezu_StopSim() {
        engine.StopSim();
    }

    
    void Phezu_ReloadShader(size_t guid, const char* fileContent) {
        engine.ReloadShader(guid, fileContent);
    }
}

#elif defined(PZ_PLATFORM_WINDOWS)

int WINAPI WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPSTR lpCmdLine, _In_ int nCmdShow) {
    Phezu::IPlatform* platform = Phezu::CreatePlatform();
    platform->Init(windowArgs);
    
    engineArgs.AllPaths = {
        Phezu::Runtime::GetAssetsPath(),
        Phezu::Runtime::GetScriptCoreDllPath(),
        Phezu::Runtime::GetMonoCoreLibsPath()
    };

    engine.Init(engineArgs, platform);
    engine.Run();

    return 0;
}

#endif
