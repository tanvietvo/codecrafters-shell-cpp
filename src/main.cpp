#include "utils.h"

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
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

bool handle_builtin(const std::vector<std::string>& tokens, const std::string& history_path);
bool handle_redirect(const std::vector<std::string>& tokens);
std::vector<std::string> split_quote(const std::string& str);
void execute_external(const std::vector<std::string>& tokens);
void execute_pipeline_generic(const std::vector<std::vector<std::string>>& commands);

int main() {
  const char* history_file_env = std::getenv("HISTFILE");
  std::string history_path = history_file_env ? history_file_env : ".shell_history";

  if (!history_path.empty())
    read_history(history_path.c_str());

  extern char** command_completion(const char*, int, int);
  rl_attempted_completion_function = command_completion;
  rl_bind_key('\t', rl_complete);

  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  while (true)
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

    if (tokens.empty())
      continue;

    //pipeline
    bool has_pipe = false;
    for (const auto& t : tokens)
    {
      if (t == "|")
      {
        has_pipe = true;
        break;
      }
    }

    if (has_pipe)
    {
      std::vector<std::vector<std::string>> commands;
      std::vector<std::string> current_cmd;
      
      for (const auto& token : tokens)
      {
        if (token == "|")
        {
          commands.push_back(current_cmd);
          current_cmd.clear();
        } else
          current_cmd.push_back(token);
      }
      commands.push_back(current_cmd);
      
      execute_pipeline_generic(commands);
      continue;
    }

    //redirect
    if (handle_redirect(tokens))
      continue;

    //builtins
    if (handle_builtin(tokens, history_path))
    {
      if (tokens[0] == "exit")
        break;
      continue;
    }

    execute_external(tokens);
  }
  write_history(history_path.c_str());
  return 0;
}
