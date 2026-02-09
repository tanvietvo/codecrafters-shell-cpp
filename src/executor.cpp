#include "utils.h"

#include <iostream>
#include <string>
#include <sys/wait.h>
#include <vector>

bool handle_builtin(const std::vector<std::string>& tokens, const std::string& history_path);

void execute_external(const std::vector<std::string>& tokens)
{
    std::string cmd = tokens[0];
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
            //Parent process
            wait(nullptr);
        else
            std::cerr << "[ERROR] Fork" << std::endl;
    }
}

void execute_pipeline_generic(const std::vector<std::vector<std::string>>& commands)
{
    int num_cmds = commands.size();
    int pipefds[2 * (num_cmds - 1)];

    for (int i = 0; i < num_cmds - 1; i++)
    {
        if (pipe(pipefds + i * 2) == -1)
        {
            std::cerr << "[ERROR] pipe" << std::endl;
            return;
        }
    }

    for (int i = 0; i < num_cmds; i++)
    {
        pid_t pid = fork();
        if (pid == 0)
        {
            if (i > 0)
                dup2(pipefds[(i - 1) * 2], STDIN_FILENO);
            if (i < num_cmds - 1)
                dup2(pipefds[i * 2 + 1], STDOUT_FILENO);

            for (int j = 0; j < 2 * (num_cmds - 1); j++)
                close(pipefds[j]);

            //Check builtin
            if (handle_builtin(commands[i], ""))
                exit(0);

            //If not builtin
            std::string path = get_path(commands[i][0]);
            if (path.empty())
            {
                std::cerr << commands[i][0] << ": command not found" << std::endl;
                exit(1);
            }

            std::vector<char*> argv;
            for (const auto& arg : commands[i])
            {
                argv.push_back(const_cast<char*>(arg.c_str()));
            }
            argv.push_back(nullptr);

            execv(path.c_str(), argv.data());
            std::cerr << "[ERROR] execv" << std::endl;
            exit(1);
        }
    }

    for (int i = 0; i < 2 * (num_cmds - 1); i++)
    {
        close(pipefds[i]);
    }

    for (int i = 0; i < num_cmds; i++)
    {
        wait(nullptr);
    }
}