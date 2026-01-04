#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <unistd.h>
using namespace std;

int main() {
  // Flush after every std::cout / std:cerr
  cout << unitbuf;
  cerr << unitbuf;

  // TODO: Uncomment the code below to pass the first stage
  while(1){
  cout << "$ ";
  string s1;
  getline(cin,s1);
  string command;
  int i=0;
  while(i<s1.size()&&s1[i]!=' '){
    command.push_back(s1[i]);
    i++;
  }
  //Checking commands
  if(command=="type"){
    string s2;
  int k=5;
  while(k<s1.size()){
    s2.push_back(s1[k]);
    k++;
  }
  if (s2 == "exit" || s2 == "echo" || s2 == "type") {
        cout << s2 << " is a shell builtin" << endl;
        continue;
      }
  const char* pathEnv = getenv("PATH");
      if (!pathEnv) {
        cout << s2 << ": not found" << endl;
        continue;
      }

      string pathStr = pathEnv;
      stringstream ss(pathStr);
      string dir;
      bool found = false;

      while (getline(ss, dir, ':')) {
        string fullPath = dir + "/" + s2;
        if (access(fullPath.c_str(), X_OK) == 0) {
          cout << s2 << " is " << fullPath << endl;
          found = true;
          break;
        }
      }

      if (!found)
        cout << s2 << ": not found" << endl;

      continue;
    }
  
    
  

  

  if(command=="exit"){
    return 0;
  }

  if(command=="echo"){
    for(int j=5;j<s1.size();j++){
      cout<<s1[j];
    }
    cout<<'\n';
    continue;
  }


  //default case
  cout<<command<<": command not found"<<endl;
  }
}
