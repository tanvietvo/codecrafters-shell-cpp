#include "utils.h"

#include <sstream>
#include <string>
#include <unistd.h>
#include <vector>

std::vector<std::string> builtins = {"echo", "exit", "type", "pwd", "cd", "history"};

std::string get_path(std::string command)
{
  std::string path_env = std::getenv("PATH");
  if (path_env.empty())
    return "";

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