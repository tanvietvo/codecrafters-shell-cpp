#include "utils.h"

#include <algorithm>
#include <cstring>
#include <dirent.h>
#include <readline/readline.h>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <vector>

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

    const char* path_env = std::getenv("PATH");
    if (path_env)
    {
      std::stringstream ss(path_env);
      std::string dir_path;

      while (std::getline(ss, dir_path, ':'))
      {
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

char** command_completion(const char* text, int start, int end)
{
  if (start == 0)
    return rl_completion_matches(text, command_generator);
  return nullptr;
}