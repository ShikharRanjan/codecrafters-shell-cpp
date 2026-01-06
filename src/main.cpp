#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <unistd.h>
#include <sys/wait.h>
#include <limits.h>
#include <fcntl.h>
using namespace std;

void launch(char **args, string outfile = "", string errfile = "")
{
    pid_t pid = fork();
    if (pid == 0)
    {
        // CHILD
        if (!outfile.empty())
        {
            int fd = open(outfile.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd < 0)
            {
                perror("open");
                exit(1);
            }
            dup2(fd, STDOUT_FILENO);
            close(fd);
        }
        if (!errfile.empty())
        {
            int fd2 = open(errfile.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd2 < 0)
            {
                perror("open");
                exit(1);
            }
            dup2(fd2, STDERR_FILENO);
            close(fd2);
        }

        execvp(args[0], args);
        perror(args[0]);
        exit(1);
    }
    else if (pid < 0)
    {
        perror("fork");
    }
    else
    {
        int status;
        waitpid(pid, &status, 0);
    }
}

bool checkIfExec(string cmd)
{
    const char *pathEnv = getenv("PATH");
    if (!pathEnv)
    {
        cout << cmd << ": not found" << endl;
        return false;
    }

    string pathStr = pathEnv;
    stringstream ss(pathStr);
    string dir;
    while (getline(ss, dir, ':'))
    {
        string fullPath = dir + "/" + cmd;
        if (access(fullPath.c_str(), X_OK) == 0)
        {
            return true;
        }
    }
    cout << cmd << ": not found" << endl;
    return false;
}

vector<string> splitargs(string s)
{
    vector<string> v;
    string cur = "";
    bool f1 = false, f2 = false;

    for (int i = 0; i < (int)s.size(); i++)
    {
        char c = s[i];
        if (c == '\\')
        {
            if (f2 && i + 1 < (int)s.size())
            {
                char next = s[i + 1];
                if (next == '"' || next == '\\')
                {
                    cur.push_back(next);
                    i++;
                }
                else
                {
                    cur.push_back('\\');
                    cur.push_back(next);
                    i++;
                }
                continue;
            }
            if (!f1 && !f2 && i + 1 < (int)s.size())
            {
                cur.push_back(s[i + 1]);
                i++;
                continue;
            }
        }

        if (c == '"' && !f1)
        {
            f2 = !f2;
            continue;
        }
        if (c == '\'' && !f2)
        {
            f1 = !f1;
            continue;
        }

        if (c == ' ' && !f1 && !f2)
        {
            if (!cur.empty())
            {
                v.push_back(cur);
                cur.clear();
            }
            continue;
        }

        cur.push_back(c);
    }

    if (!cur.empty())
        v.push_back(cur);
    return v;
}

int main()
{
    cout << unitbuf;
    cerr << unitbuf;
    while (true)
    {
        cout << "$ ";
        string line;
        if (!getline(cin, line))
            break;
        if (line.empty())
            continue;

        vector<string> parts = splitargs(line);
        if (parts.empty())
            continue;

        // --- Redirection Detection (handle '>' / '1>' and '2>') ---
        bool redirect = false;
        bool redirecterr = false;
        bool stdout_append = false;
        bool berr_append = false;
        string outfile = "";
        string errfile = "";
        string outfileAP = "";
        string err_append="";

        for (int i = 0; i < (int)parts.size(); i++)
        {
            if (parts[i] == ">" || parts[i] == "1>")
            {
                redirect = true;
                if (i + 1 < (int)parts.size())
                    outfile = parts[i + 1];
                parts.erase(parts.begin() + i, parts.begin() + i + 2);
                break;
            }
            if (parts[i] == "2>>" || parts[i] == ">>")
            {
                berr_append = true;
                if (i + 1 < (int)parts.size())
                    err_append = parts[i + 1];
                parts.erase(parts.begin() + i, parts.begin() + i + 2);
                break;
            }

            if (parts[i] == ">>" || parts[i] == "1>>")
            {
                stdout_append = true;
                if (i + 1 < (int)parts.size())
                    outfileAP = parts[i + 1];
                parts.erase(parts.begin() + i, parts.begin() + i + 2);
                break;
            }
            if (parts[i] == "2>")
            {
                redirecterr = true;
                if (i + 1 < (int)parts.size())
                    errfile = parts[i + 1];
                parts.erase(parts.begin() + i, parts.begin() + i + 2);
                break;
            }
        }

        if (parts.empty())
            continue;

        string cmd = parts[0];

        // --- Setup for Redirection in Parent (builtins) ---
        int saved_stdout = -1, saved_stderr = -1;

        int fd = -1, fderr = -1;

        int saved_stdout_append = -1;int saved_stderr_append=-1;
        int fd_append = -1;

        if (redirect)
        {
            fd = open(outfile.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd < 0)
            {
                perror("open");
                continue;
            }
            saved_stdout = dup(STDOUT_FILENO);
            dup2(fd, STDOUT_FILENO);
        }
        if (redirecterr)
        {
            fderr = open(errfile.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fderr < 0)
            {
                perror("open");
                if (redirect)
                {
                    dup2(saved_stdout, STDOUT_FILENO);
                    close(fd);
                    close(saved_stdout);
                }
                continue;
            }
            saved_stderr = dup(STDERR_FILENO);
            dup2(fderr, STDERR_FILENO);
        }
        if (stdout_append)
        {
            fd_append = open(outfileAP.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
            if (fd_append < 0)
            {
                perror("open");
                continue;
            }
            saved_stdout_append = dup(STDOUT_FILENO);
            dup2(fd_append, STDOUT_FILENO);
        }
        if (berr_append)
        {
            fd = open(err_append.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
            if (fd < 0)
            {
                perror("open");
                continue;
            }
            saved_stderr_append = dup(STDERR_FILENO);
            dup2(fd, STDERR_FILENO);
        }

        // --- Builtins ---
        if (cmd == "exit")
        {
            if (redirect)
            {
                dup2(saved_stdout, STDOUT_FILENO);
                close(fd);
                close(saved_stdout);
            }
            if (redirecterr)
            {
                dup2(saved_stderr, STDERR_FILENO);
                close(fderr);
                close(saved_stderr);
            }
            if (stdout_append)
            {
                dup2(saved_stdout_append, STDOUT_FILENO);
                close(fd_append);
                close(saved_stdout_append);
            }
            if (berr_append)
            {
                dup2(saved_stderr_append, STDERR_FILENO);
                close(fd);
                close(saved_stderr_append);
            }
            return 0;
        }

        if (cmd == "echo")
        {
            for (size_t i = 1; i < parts.size(); i++)
            {
                cout << parts[i];
                if (i + 1 < parts.size())
                    cout << " ";
            }
            cout << '\n';
            goto end_builtin;
        }

        if (cmd == "type" && parts.size() >= 2)
        {
            string target = parts[1];
            if (target == "exit" || target == "echo" || target == "type" || target == "pwd" || target == "cd")
                cout << target << " is a shell builtin" << endl;
            else
            {
                const char *pathEnv = getenv("PATH");
                string pathStr = pathEnv ? pathEnv : "";
                stringstream ss(pathStr);
                string dir;
                bool found = false;
                while (getline(ss, dir, ':'))
                {
                    string fullPath = dir + "/" + target;
                    if (access(fullPath.c_str(), X_OK) == 0)
                    {
                        cout << target << " is " << fullPath << endl;
                        found = true;
                        break;
                    }
                }
                if (!found)
                    cout << target << ": not found" << endl;
            }
            goto end_builtin;
        }

        if (cmd == "cd")
        {
            if (parts.size() == 1 || parts[1] == "~")
                chdir(getenv("HOME"));
            else if (chdir(parts[1].c_str()) != 0)
                cout << "cd: " << parts[1] << ": No such file or directory" << endl;
            goto end_builtin;
        }

        if (cmd == "pwd")
        {
            char buf[1024];
            if (getcwd(buf, sizeof(buf)) != NULL)
                cout << buf << "\n";
            goto end_builtin;
        }

        // --- External command: pass both outfile and errfile ---
        if (checkIfExec(cmd))
        {
            vector<char *> args;
            for (auto &p : parts)
                args.push_back(const_cast<char *>(p.c_str()));
            args.push_back(nullptr);
            launch(args.data(), outfile, errfile); // <-- pass errfile also
        }

    end_builtin:
        // --- Restore stdout/stderr if redirected ---
        if (redirect)
        {
            dup2(saved_stdout, STDOUT_FILENO);
            close(fd);
            close(saved_stdout);
        }
        if (redirecterr)
        {
            dup2(saved_stderr, STDERR_FILENO);
            close(fderr);
            close(saved_stderr);
        }
        if (stdout_append)
        {
            dup2(saved_stdout_append, STDOUT_FILENO);
            close(fd_append);
            close(saved_stdout_append);
        }
        if (berr_append)
        {
            dup2(saved_stderr_append, STDERR_FILENO);
            close(fd);
            close(saved_stderr_append);
        }
    }
}