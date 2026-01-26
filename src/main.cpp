#include <iostream>
#include <string>

int main() {
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;
  
  std::string command;
  while(1)
  {
    std::cout << "$ ";

    std::getline(std::cin, command);

    if (command == "exit")
      break;

    auto pos = command.find(' ');
    std::string cmd = command.substr(0, pos);
    std::string arg = command.substr(pos + 1, command.length());

    if (cmd == "echo")
      std::cout << arg << std::endl;
    else if (cmd == "type")
    {
      if (arg == "echo" || arg == "exit" || arg == "type")
        std::cout << arg << " is a shell builtin" << std::endl;
      else
        std::cout << arg << ": not found" << std::endl;
    }
    else
      std::cout << command << ": command not found" << std::endl;
  }
}
