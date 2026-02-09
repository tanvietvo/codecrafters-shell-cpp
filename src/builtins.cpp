#include "utils.h"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <linux/limits.h>
#include <readline/history.h>
#include <string>
#include <unistd.h>
#include <vector>

bool handle_builtin(const std::vector<std::string>& tokens, const std::string& history_path)
{
  if (tokens.empty())
    return false;

  std::string cmd = tokens[0];
  if (cmd == "exit")
  {
    if (!history_path.empty())
      write_history(history_path.c_str());
    return true;
  }
  else if (cmd == "cd")
  {
    const char* home = std::getenv("HOME");
    std::string dir = (tokens.size() < 2 || tokens[1] == "~") ? (home ? home : ".") : tokens[1];
    
    if (std::filesystem::exists(dir))
      std::filesystem::current_path(dir);
    else
      std::cerr << "cd: " << dir << ": No such file or directory" << std::endl;
    return true;
  }
  else if (cmd == "pwd")
  {
    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof(cwd)) != nullptr)
      std::cout << cwd << std::endl;
    else
      std::cerr << "[ERROR] getcwd" << std::endl;
    return true;
  }
  else if (cmd == "echo")
  {
    for (size_t item = 1; item < tokens.size(); item++)
      std::cout << tokens[item] << (item == tokens.size() - 1 ? "" : " ");
    std::cout << std::endl;
    return true;
  }
  else if (cmd == "type")
  {
    if (tokens.size() < 2)
        return true;

    std::string arg = tokens[1];
    if (std::find(builtins.begin(), builtins.end(), arg) != builtins.end())
      std::cout << arg << " is a shell builtin" << std::endl;
    else
    {
      std::string path = get_path(arg);
      if (path.empty())
        std::cout << arg << ": not found" << std::endl;
      else
        std::cout << arg << " is " << path << std::endl;
    }
    return true;
  }
  else if (cmd == "history")
  {
    HISTORY_STATE* state = history_get_history_state();
    static int last = 0;
    
    if (tokens.size() == 1)
    {
      if (state && state->entries)
      {
        for (size_t i = 0; i < state->length; i++)
          std::cout << i + 1 << "  " << state->entries[i]->line << std::endl;
      }
    }
    else if (tokens.size() >= 2)
    {
      std::string flag = tokens[1];
      const char* history_path = tokens.size() >= 3 ? tokens[2].c_str() : ".shell_history";

      if (flag == "-r")
        read_history(history_path);
      else if (flag == "-w")
        write_history(history_path);
      else if (flag == "-a")
      {
        append_history(state->length - last, history_path);
        last = state->length;
      }
      else
      {
        int n = std::atoi(tokens[1].c_str());
        int start = (state->length > n) ? state->length - n : 0;
        for (int i = start; i < state->length; i++)
          std::cout << i + history_base << "  " << state->entries[i]->line << std::endl;
      }
    }
    free(state);
    return true;
  }
  return false;
}