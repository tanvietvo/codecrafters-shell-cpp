#include <cstdlib>
#include <iostream>
#include <string>
#include <sstream>
#include <unistd.h>

std::string get_path(std::string command)
{
  std::string path_env = std::getenv("PATH");
  std::stringstream ss(path_env);
  std::string path;

  while (std::getline(ss, path, ':'))
  {
    std::string full_path = path + "/" + command;
    if (access(full_path.c_str(), X_OK) == 0)
      return full_path;
  }
  return "";
}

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
      {
        std::string path = get_path(arg);
        if (path.empty())
          std::cout << arg << ": not found" << std::endl;
        else
          std::cout << arg << " is " << path << std::endl;
      }
    }
    else
      std::cout << command << ": command not found" << std::endl;
  }
}
