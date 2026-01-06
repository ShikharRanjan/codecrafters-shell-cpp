#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <unistd.h>
#include <sys/wait.h>
#include <limits.h>
using namespace std;

void launch(char **args)
{
    pid_t pid = fork();
    if (pid == 0)
    {
        // child process
        execvp(args[0], args);
        // only reaches here if execvp fails
        perror(args[0]);
        exit(1);
    }
    else if (pid < 0)
    {
        perror("fork");
    }
    else
    {
        // parent waits for child to finish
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
    bool found = false;

    while (getline(ss, dir, ':'))
    {
        string fullPath = dir + "/" + cmd;
        if (access(fullPath.c_str(), X_OK) == 0)
        {
            return true;
            found = true;
            break;
        }
    }

    if (!found)
        cout << cmd << ": not found" << endl;

    return false;
}
vector<string> splitargs(string s)
{
    vector<string> v;
    string cur = "";
    bool flag1 = false, flag2 = false;

    for (int i = 0; i < s.size(); i++)
    {

        char c = s[i];
        if (flag2 && c == '\\' && i + 1 < s.size())
        {
            if (s[i + 1] == '"' || s[i + 1] == '\\')
            {
                cur.push_back(s[i + 1]);
                i++;
                continue;
            }
        }

        if (c == '\\' && !flag1)
        {

            cur += s[i + 1];
            i++;
            continue;
        }

        if(c == '"' && !flag1) {
    int backslashCount = 0;
    int j = i - 1;
    while (j >= 0 && s[j] == '\\') {
        backslashCount++;
        j--;
    }
    // toggle quote only if even number of backslashes before it
    if (backslashCount % 2 == 0)
        flag2 = !flag2;
    else
        cur.push_back(c);
    continue;
}

        else if (c == '\'' && !flag2)
        {
            flag1 = !flag1;
        }
        else if ((c == ' ') && !flag1 && !flag2)
        {
            if (!cur.empty())
            {
                v.push_back(cur);
                cur.clear();
            }
        }

        else
        {
            cur.push_back(c);
        }
    }
    if (!cur.empty())
    {
        v.push_back(cur);
    }

    return v;
}

int main(int argc, char **argv)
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

        // Split the input line into tokens

        vector<string> parts = splitargs(line);

        string cmd = parts[0];
        vector<char *> args;
        for (auto &p : parts)
            args.push_back(const_cast<char *>(p.c_str()));
        args.push_back(nullptr);
        // --------------------------
        // Built-in: exit
        // --------------------------
        if (cmd == "exit")
        {
            return 0;
        }

        // --------------------------
        // Built-in: echo
        // --------------------------
        if (cmd == "echo")
        {
            for (size_t i = 1; i < parts.size(); i++)
            {
                cout << parts[i];
                if (i + 1 < parts.size())
                    cout << " ";
            }
            cout << '\n';
            continue;
        }

        // --------------------------
        // Built-in: type
        // --------------------------
        if (cmd == "type" && parts.size() >= 2)
        {
            string target = parts[1];

            // Check if it's a builtin
            if (target == "exit" || target == "echo" || target == "type" || target == "pwd" || target == "cd")
            {
                cout << target << " is a shell builtin" << endl;
                continue;
            }

            // Otherwise, check PATH
            const char *pathEnv = getenv("PATH");
            if (!pathEnv)
            {
                cout << target << ": not found" << endl;
                continue;
            }

            string pathStr = pathEnv;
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
            ;

            continue;
        }

        if (cmd == "cd")
        {
            if (parts[1] == "~")
            {
                chdir(getenv("HOME"));
                continue;
            }
            int tok = chdir(args[1]);
            if (tok != 0)
            {
                cout << "cd: " << args[1] << ": No such file or directory" << endl;
            }
            continue;
        }
        if (cmd == "pwd")
        {
            char buf[1024];
            if (getcwd(buf, sizeof(buf)) != NULL)
            {
                cout << buf << "\n";
            }
            continue;
        }

        // --------------------------
        // External command
        // --------------------------
        if (!checkIfExec(cmd))
        {
            continue;
        };
        launch(args.data());
    }
}
