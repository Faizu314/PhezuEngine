#include "EditorCore.hpp"
#include "EditorDefines.hpp"

#include <fstream>
#include <sstream>

namespace Phezu::Editor {

    bool EditorCore::ExecuteCommand(const Command& command) {
        printf("Executing command of type %s\n", command.CommandType);

        return false;
    }

}