#include <fcntl.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

void execute_redirection(std::vector<char*> args, const char* file_name, int target_fd, bool is_append)
{
  pid_t pid = fork();
  if (pid == -1)
    throw std::runtime_error("[ERROR] Fork");

  if (pid == 0)
  {
    //Child process
    int flags = O_WRONLY | O_CREAT | (is_append ? O_APPEND : O_TRUNC);
    int fd = open(file_name, flags, 0644);

    if (fd < 0)
    {
      std::cerr << "[ERROR] Open" << std::endl;
      return;
    }

    if (dup2(fd, target_fd) < 0)
    {
      std::cerr << "[ERROR] dup2" << std::endl;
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

bool handle_redirect(const std::vector<std::string>& tokens)
{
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
        return true;
    }
    return false;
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