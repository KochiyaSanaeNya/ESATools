#include<fstream>
#include<iostream>
#include<vector>
using namespace std;
struct np {
    string name;
    string password;
};
int main() {
    fstream file;
    file.open("users.txt", std::ios::in);
    vector<np> npv;
    if (!file) cerr<<"INVALID FILE"<<endl;
    string line;
    while (getline(file,line)) {
        size_t pos = line.find(':');
        if (pos == std::string::npos) continue;
        string name = line.substr(0, pos);
        string password = line.substr(pos + 1);
        np tmp;
        tmp.name = name;
        tmp.password = password;
        npv.push_back(tmp);
    }
    np input;
    cout << "Input Username Password"<<endl;
    cin>>input.name>>input.password;
    bool exists = false;
    for (const auto& u : npv) {
        if (u.name == input.name) {
            exists = true;
            break;
        }
    }
    if (!exists) {
        file.close();
        string out = input.name+":"+input.password;
        file.open("users.txt", std::ios::app);
        file<<out<<endl;
    } else {
        cerr<<"REPEAT USER";
    }
}
