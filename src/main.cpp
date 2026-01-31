#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <sstream>
#include <sys/types.h>
#include <unistd.h>
#include <sys/wait.h>
#include <vector>
#include <climits>
#include <sys/stat.h>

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

std::vector<std::string> split_quote(const std::string& str)
{
  std::vector<std::string> args;
  std::string current;

  bool in_squote = false;
  bool in_dquote = false;
  bool has_content = false;
  bool escaped = false;

  for (size_t i = 0; i < str.length(); i++)
  {
    char c = str[i];

    if (escaped)
    {
      current += c;
      escaped = false;
      has_content = true;
      continue;
    }

    if (c == '\\' && !in_squote)
    {
      if (in_dquote)
      {
        char next = (i + 1 < str.length()) ? str[i + 1] : '\0';
        if (next == '\"' || next == '\\' || next == '$' || next == '\n')
          escaped = true;
        else
          current += c;
      }
      else
        escaped = true;
    }
    else if (c == '\'' && !in_dquote)
    {
      in_squote = !in_squote;
      has_content = true;
    }
    else if (c == '\"' && !in_squote)
    {
      in_dquote = !in_dquote;
      has_content = true;
    }
    else if (std::isspace(c) && !in_squote && !in_dquote)
    {
      if (has_content || !current.empty())
      {
        args.push_back(current);
        current = "";
        has_content = false;
      }
    }
    else
    {
      current += c;
      has_content = true;
    }
  }
  if (has_content || !current.empty())
    args.push_back(current);
  return args;
}

int main() {
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  std::string command;
  while(1)
  {
    std::cout << "$ ";

    if (!std::getline(std::cin, command))
      break;

    if (command.empty())
      continue;

    std::vector<std::string> tokens = split_quote(command);
    std::string token;

    if (tokens.empty())
      continue;

    std::string cmd = tokens[0];

    if (cmd == "exit")
      break;

    if (cmd == "cd")
    {
      std::string dir = (tokens[1] == "~") ? std::getenv("HOME") : tokens[1];
      if (std::filesystem::exists(dir))
        std::filesystem::current_path(dir);
      else
        std::cout << "cd: " << dir << ": No such file or directory" << std::endl;

        // struct stat st;
        // const char* dir = tokens[1].c_str();
        // if (stat(dir, &st) == 0 && S_ISDIR(st.st_mode))
        //   chdir(dir);
        // else
        //   std::cout << "cd: " << tokens[1] << ": No such file or directory" << std::endl;

    }
    else if (cmd == "pwd")
    {
      char cwd[PATH_MAX];
      if (getcwd(cwd, sizeof(cwd)) != nullptr)
        std::cout << cwd << std::endl;
      else
        perror("getcwd");
    }
    else if (cmd == "echo")
    {
      for (size_t item = 1; item < tokens.size(); item++)
        std::cout << tokens[item] << " ";
      std::cout << std::endl;
    }
    else if (cmd == "type")
    {
      std::string arg = tokens[1];
      if (arg == "echo" || arg == "exit" || arg == "type" || arg == "pwd" || arg == "cd")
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
    {
      std::string path = get_path(cmd);
      if (path.empty())
        std::cout << cmd << ": command not found" << std::endl;
      else
      {
        pid_t pid = fork();
        if (pid == 0)
        {
          //Child process
          std::vector<char*> argv;
          for (auto& s : tokens)
              argv.push_back(const_cast<char*>(s.c_str()));
          argv.push_back(nullptr);

          execv(path.c_str(), argv.data());
          perror("execv");
          exit(1);
        }
        else if (pid > 0)
        {
          //Parent process
          int status;
          waitpid(pid, &status, 0);
        }
        else
          perror("fork");
      }
    }
  }
}
