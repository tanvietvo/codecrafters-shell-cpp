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
    if (command.compare("exit") == 0)
      break;

    if (command.substr(0, 4) == "echo")
    {
      if (command.length() > 4)
        std::cout << command.substr(5, command.length()) << std::endl;
      else
        std::cout << "" << std::endl;
    }
    else
      std::cout << command << ": command not found" << std::endl;
  }
}
