#include <iostream>
#include <string>

#include "EditorCore.hpp"
#include "Parser.hpp"

int main(int argc, const char* argv[]) {
	printf("Starting Editor Shell\n");

	{
		std::string input;
		Phezu::Editor::Command command{};
		Phezu::Editor::EditorCore editorShell;

		while (true) {
			printf("> ");

			if (!std::getline(std::cin, input))
				break;

			ParseInput(input, command);

			if (command.CommandType == "exit" || !editorShell.ExecuteCommand(command))
				break;
		}
	}

	return 0;
}
