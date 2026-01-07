#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <unistd.h>
#include <sys/wait.h>
#include <limits.h>
#include <fcntl.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <sys/stat.h>
#include <cstdlib>
#include <cctype>

using namespace std;

// --- Readline tab completion same as second code ---
int handle_tab(int count, int key){
    cout<<"boom"<<endl;
    string current_text = rl_line_buffer;
    if(current_text == "ech"){
        rl_insert_text("o ");
        rl_redisplay(); 
    }
    else if (current_text == "exi") {
        rl_insert_text("t ");
        rl_redisplay();
    }
    
    return 0;
}

// --- Helper functions ---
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

vector<string> split_path(const string &s){
    vector<string> dirs;
    string curr="";
    for(char c:s){
        if(c==':'){
            if(!curr.empty()) dirs.push_back(curr);
            curr="";
        } else {
            curr.push_back(c);  
        }
    }
    if(!curr.empty()) dirs.push_back(curr);
    return dirs;
}

string find_executable(const string& cmd,const vector<string>& path_dirs){
    struct stat st;
    for(const auto& dir:path_dirs){
        string full=dir+"/"+cmd;
        if(stat(full.c_str(),&st)==0 && S_ISREG(st.st_mode) && access(full.c_str(),X_OK)==0){
            return full;
        }
    }
    return "";
}

// --- Launch external command ---
void launch(char **args, string outfile = "", bool out_append = false, string errfile = "", bool err_append = false)
{
    pid_t pid = fork();
    if (pid == 0)
    {
        if (!outfile.empty())
        {
            int flags = O_WRONLY | O_CREAT | (out_append ? O_APPEND : O_TRUNC);
            int fd = open(outfile.c_str(), flags, 0644);
            if (fd < 0)
            {
                perror(("open " + outfile).c_str());
                exit(1);
            }
            dup2(fd, STDOUT_FILENO);
            close(fd);
        }
        if (!errfile.empty())
        {
            int flags = O_WRONLY | O_CREAT | (err_append ? O_APPEND : O_TRUNC);
            int fd2 = open(errfile.c_str(), flags, 0644);
            if (fd2 < 0)
            {
                perror(("open " + errfile).c_str());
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
        wait(nullptr);
    }
}

int main()
{
    cout << std::unitbuf;
    cerr << std::unitbuf;

    // --- Bind tab to our handle_tab function ---
    rl_bind_key('\t', handle_tab);

    string prompt="$ ";
    const char* path_raw=getenv("PATH");
    vector<string> path_dirs;
    if(path_raw!=nullptr){
        path_dirs=split_path(path_raw);
    }

    int saved_stdout=dup(STDOUT_FILENO);
    int saved_stderr=dup(STDERR_FILENO);

    while(true)
    {
        dup2(saved_stdout,STDOUT_FILENO);
        dup2(saved_stderr,STDERR_FILENO);

        
#ifdef HAVE_READLINE
    // --- readline path ---
    char* input = readline(prompt.c_str());
    if (!input) break;
    string line = input;
    free(input);
#else
    // --- fallback for environments without readline ---
    // Use write() to guarantee exact "$ " prompt for tests
    ssize_t wrote = write(STDOUT_FILENO, prompt.c_str(), (ssize_t)prompt.size());
    (void)wrote;           // ignore return
    fflush(stdout);        // ensure prompt is flushed
    string line;
    if (!std::getline(cin, line)) break; // EOF -> exit
#endif

        vector<string> parts=splitargs(line);
        if(parts.empty()) continue;

        bool redirect=false, redirecterr=false;
        bool stdout_append=false, stderr_append=false;
        string outfile="", errfile="", outfile_app="", errfile_app="";

        // --- parse redirections ---
        for(int i=0;i<(int)parts.size();){
            if((parts[i]==">" || parts[i]=="1>") && i+1<(int)parts.size()){
                redirect=true; stdout_append=false; outfile=parts[i+1];
                parts.erase(parts.begin()+i, parts.begin()+i+2); continue;
            }
            if(parts[i]=="2>" && i+1<(int)parts.size()){
                redirecterr=true; stderr_append=false; errfile=parts[i+1];
                parts.erase(parts.begin()+i, parts.begin()+i+2); continue;
            }
            if((parts[i]==">>" || parts[i]=="1>>") && i+1<(int)parts.size()){
                stdout_append=true; redirect=false; outfile_app=parts[i+1];
                parts.erase(parts.begin()+i, parts.begin()+i+2); continue;
            }
            if(parts[i]=="2>>" && i+1<(int)parts.size()){
                stderr_append=true; redirecterr=false; errfile_app=parts[i+1];
                parts.erase(parts.begin()+i, parts.begin()+i+2); continue;
            }
            ++i;
        }

        if(parts.empty()) continue;
        string cmd=parts[0];

        // --- Builtins ---
        if(cmd=="exit") return 0;

        if(cmd=="echo"){
            for(size_t i=1;i<parts.size();i++){
                if(i>1) cout<<" ";
                cout<<parts[i];
            }
            cout<<endl;
            continue;
        }

        if(cmd=="pwd"){
            char buf[PATH_MAX];
            if(getcwd(buf,sizeof(buf))!=nullptr) cout<<buf<<endl;
            continue;
        }

        if(cmd=="cd"){
            if(parts.size()<2) continue;
            string dir=parts[1];
            if(dir=="~") dir=getenv("HOME");
            if(chdir(dir.c_str())!=0) cout<<"cd: "<<dir<<": No such file or directory"<<endl;
            continue;
        }

        if(cmd=="type" && parts.size()>=2){
            string x=parts[1];
            if(x=="echo" || x=="type" || x=="exit" || x=="pwd" || x=="cd")
                cout<<x<<" is a shell builtin"<<endl;
            else {
                string full=find_executable(x,path_dirs);
                if(!full.empty()) cout<<x<<" is "<<full<<endl;
                else cout<<x<<": not found"<<endl;
            }
            continue;
        }

        // --- External commands ---
        string full=find_executable(cmd,path_dirs);
        if(!full.empty()){
            vector<char*> argv;
            for(auto &p: parts) argv.push_back(const_cast<char*>(p.c_str()));
            argv.push_back(nullptr);

            string child_out="", child_err="";
            bool child_out_append=false, child_err_append=false;
            if(redirect) { child_out=outfile; child_out_append=false; }
            if(stdout_append) { child_out=outfile_app; child_out_append=true; }
            if(redirecterr) { child_err=errfile; child_err_append=false; }
            if(stderr_append) { child_err=errfile_app; child_err_append=true; }

            launch(argv.data(), child_out, child_out_append, child_err, child_err_append);
            continue;
        }

        cout<<line<<": command not found"<<endl;
    }
    return 0;
}
