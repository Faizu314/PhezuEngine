// Copyright (c) 2026 Phezu
// Licensed under the MIT License

#pragma once

#include <filesystem>

namespace Phezu::Editor {

    constexpr size_t COMMAND_ARGS_COUNT = 10;

    struct Command {
        char* CommandType;
        char* Arguments[COMMAND_ARGS_COUNT];
    };

    class EditorCore {
    public:
        EditorCore() = default;
    public:
        bool ExecuteCommand(const Command& command);
    };
}