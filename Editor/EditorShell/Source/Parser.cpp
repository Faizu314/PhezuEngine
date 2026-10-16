#include <vector>
#include "Parser.hpp"

#include <filesystem>

namespace Phezu::Editor {

    void TokenizeInput(const std::string& input, std::string& type, std::vector<std::string>& args) {
        args.clear();

        bool state = false; // false -> space, true -> token
        int index = 0;
        for (int i = 0; i < input.size(); i++) {
            const char c = input[i];

            if (!state || i == 0) {
                if (c != ' ')
                    state = true;
                else
                    index = i;
            }
            else {
                if (c == ' ') {
                    type = input.substr(index, i - index);
                    index = i + 1;
                    break;
                }
                if (i == input.size() - 1) {
                    type = input.substr(index, i - index + 1);
                    return;
                }
            }
        }

        std::transform(type.begin(), type.end(), type.begin(), ::tolower);

        state = false; // false -> string not started, true -> string started
        for (int i = index; i < input.size(); i++) {
            const char c = input[i];

            if (!state || i == index) {
                if (c == '"') {
                    state = true;
                    index = i + 1;
                }
            }
            else {
                if (c == '"') {
                    args.push_back(input.substr(index, i - index));
                    state = false;
                }
            }
        }
    }

    void ParseInput(const std::string& input, Command& commandObj) {
        for (int i = 0; i < 4; i++) {
            if (commandObj.Arguments[i] != nullptr)
                delete commandObj.Arguments[i];
        }
        std::memset(&commandObj, 0, sizeof(Command));

        std::string commandType;
        std::vector<std::string> tokens;
        TokenizeInput(input, commandType, tokens);

        commandObj.CommandType = new char[commandType.size() + 1];
        std::memcpy(commandObj.CommandType, commandType.data(), commandType.size());
        commandObj.CommandType[commandType.size()] = '\0';

        for (size_t i = 0; i < tokens.size(); i++) {
            std::filesystem::path path(tokens[i]);
            commandObj.Arguments[i] = new char[tokens[i].size() + 1];
            std::memcpy(commandObj.Arguments[i], tokens[i].data(), tokens[i].size());
            commandObj.Arguments[i][tokens[i].size()] = '\0';
        }
    }
}
