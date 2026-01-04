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
  string command;
  getline(cin,command);

  //Checking commands
  if(command=="exit"){
    return 0;
  }

  if(command.size()>=4&&command[0]=='e'&&command[1]=='c'&&command[2]=='h'&&command[3]=='o'){
    for(int i=5;i<command.size();i++){
      cout<<command[i];
    }
    cout<<'\n';
    continue;
  }


  //default case
  cout<<command<<": command not found"<<endl;
  }
}
