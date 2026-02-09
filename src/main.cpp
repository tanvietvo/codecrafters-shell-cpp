#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <sstream>
#include <sys/types.h>
#include <unistd.h>
#include <sys/wait.h>
#include <vector>
#include <climits>
#include <sys/stat.h>
#include <fcntl.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <dirent.h>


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

void execute_redirection(std::vector<char*> args, const char* file_name, int target_fd, bool is_append)
{
  pid_t pid = fork();
  if (pid == -1)
    throw std::runtime_error("[ERROR] Fork");
  if (pid == 0)
  {
    //Child process
    int flags = O_WRONLY | O_CREAT;
    flags |= is_append ? O_APPEND : O_TRUNC;

    int fd = open(file_name, flags, 0644);
    if (fd < 0)
    {
      std::cerr << "[ERROR] Open" << std::endl;
      return;
    }

    if (dup2(fd, target_fd) < 0)
    {
      std::cerr << "[ERROR] STD file" << std::endl;
      return;
    }

    close(fd);
    execvp(args[0], args.data());
    std::cerr << "[ERROR] Execvp" << std::endl;
    return;
  }
  else
    wait(NULL);
}

std::vector<std::string> builtins = {
    "exit",
    "cd",
    "pwd",
    "echo",
    "type",
    "history"
};

char* command_generator (const char* text, int state)
{
  static std::vector<std::string> matches;
  static size_t match_index;

  if (state == 0)
  {
    matches.clear();
    match_index = 0;
    std::string prefix(text);
    size_t len = prefix.length();

    for (const auto& b : builtins)
    {
      if (b.compare(0, len, prefix) == 0)
        matches.push_back(b);
    }

    const char* path_env_ptr = std::getenv("PATH");
    if (!path_env_ptr)
      path_env_ptr = "";

    if (path_env_ptr)
    {
      std::string path_env(path_env_ptr);
      std::stringstream ss(path_env);
      std::string dir_path;

      while (std::getline(ss, dir_path, ':'))
      {
        if (dir_path.empty())
          continue;

        DIR* dir = opendir(dir_path.c_str());
        if (!dir)
          continue;

        struct dirent* entry;
        while ((entry = readdir(dir)) != nullptr)
        {
          if (entry->d_name[0] == '.')
            continue;

          if (strncmp(entry->d_name, text, len) == 0)
          {
            std::string full_path = dir_path + "/" + entry->d_name;

            struct stat st;
            if (stat(full_path.c_str(), &st) == 0 && st.st_mode & S_IXUSR)
              matches.push_back(entry->d_name);
          }
        }
        closedir(dir);
      }
    }

    std::sort(matches.begin(), matches.end());
    matches.erase(std::unique(matches.begin(), matches.end()), matches.end());
  }
  
  if (match_index < matches.size())
    return strdup(matches[match_index++].c_str());
  return nullptr;
}

char** command_completetion(const char* text, int start, int end)
{
  if (start == 0)
    return rl_completion_matches(text, command_generator);
  return nullptr;
}

int main() {
  const char* history_file_env = std::getenv("HISTFILE");
  std::string history_path = history_file_env ? history_file_env : ".shell_history";

  if (!history_path.empty())
    read_history(history_path.c_str());

  rl_attempted_completion_function = command_completetion;
  rl_bind_key('\t', rl_complete);

  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  while(true)
  {
    char* input = readline("$ ");

    // Check for EOF (Ctrl+D)
    if (!input)
      break;

    if (*input)
      add_history(input);

    std::string command(input);
    free(input);

    if (command.empty())
      continue;

    std::vector<std::string> tokens = split_quote(command);
    std::string token;

    if (tokens.empty())
      continue;

    int redirect_idx = -1;
    int target_fd = STDOUT_FILENO;
    bool is_append = false;
    for (size_t i = 0; i < tokens.size(); i++)
    {
      if (tokens[i] == ">" || tokens[i] == "1>")
      {
        redirect_idx = i;
        target_fd = STDOUT_FILENO;
        is_append = false;
        break;
      }
      else if (tokens[i] == ">>" || tokens[i] == "1>>")
      {
        redirect_idx = i;
        target_fd = STDOUT_FILENO;
        is_append = true;
        break;
      }
      else if (tokens[i] == "2>")
      {
        redirect_idx = i;
        target_fd = STDERR_FILENO;
        is_append = false;
        break;
      }
      else if (tokens[i] == "2>>")
      {
        redirect_idx = i;
        target_fd = STDERR_FILENO;
        is_append = true;
        break;
      }
    }

    if (redirect_idx != -1 && redirect_idx + 1 < tokens.size())
    {
      std::string file_name = tokens[redirect_idx + 1];
      std::vector<char*> argv;

      for (int i = 0; i < redirect_idx; ++i)
        argv.push_back(const_cast<char*>(tokens[i].c_str()));
      argv.push_back(nullptr);

      execute_redirection(argv, file_name.c_str(), target_fd, is_append);
      continue;
    }

    std::string cmd = tokens[0];

    if (cmd == "exit")
    {
      if (!history_path.empty())
        write_history(history_path.c_str());
      break;
    }

    if (cmd == "cd")
    {
      std::string dir = (tokens[1] == "~") ? std::getenv("HOME") : tokens[1];
      if (std::filesystem::exists(dir))
        std::filesystem::current_path(dir);
      else
        std::cout << "cd: " << dir << ": No such file or directory" << std::endl;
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
      if (arg == "echo" || arg == "exit" || arg == "type" || arg == "pwd" || arg == "cd" || arg == "history")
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
    else if (cmd == "history")
    {
      const char* history_path = tokens.size() >= 3 ? tokens[2].c_str() : ".shell_history";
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

        if (flag == "-r")
        {
          if (read_history(history_path) != 0)
            std::cerr << "[ERROR] Read history file." << std::endl;
        }
        else if (flag == "-w")
        {
          if (write_history(history_path) != 0)
            std::cerr << "[ERROR] Write history file." << std::endl;
        }
        else if (flag == "-a")
        {
          if (append_history(state->length - last, history_path) != 0)
            std::cerr << "[ERROR] Append history file." << std::endl;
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
          std::cerr << "[ERROR] Execv" << std::endl;
          exit(1);
        }
        else if (pid > 0)
        {
          //Parent process
          int status;
          waitpid(pid, &status, 0);
        }
        else
          std::cerr << "[ERROR] Fork" << std::endl;
      }
    }
  }
  write_history(history_path.c_str());
  return 0;
}
