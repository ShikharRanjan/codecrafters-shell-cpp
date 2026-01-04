#include <iostream>
#include <string>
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
  if(s2=="exit"){
    cout<<"exit is a shell builtin"<<endl;
    continue;
  }
  else if (s2=="echo"){
    cout<<"echo is a shell builtin"<<endl;
  }
  else if (s2=="type"){
    cout<<"type is a shell builtin"<<endl;
  }
  else
  {
    cout<<s2<<": not found"<<endl;
  }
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
