#include <fstream>
#include <sstream>
#include <string>
#include <map>
#include <filesystem>
#include <sys/stat.h>
#include <cstdlib>

std::string trim(const std::string& s){
    size_t a=s.find_first_not_of(" \t\r\n");
    size_t b=s.find_last_not_of(" \t\r\n");
    return a==std::string::npos?"":s.substr(a,b-a+1);
}

std::string readFile(const std::string& p){
    std::ifstream f(p);
    std::stringstream ss;
    ss<<f.rdbuf();
    return ss.str();
}

void writeFile(const std::string& p,const std::string& c){
    std::ofstream f(p,std::ios::trunc);
    f<<c;
    f<<std::endl;
}

void replaceAll(std::string& s,const std::string& a,const std::string& b){
    size_t pos=0;
    while((pos=s.find(a,pos))!=std::string::npos){
        s.replace(pos,a.size(),b);
        pos+=b.size();
    }
}

std::map<std::string,std::string> readVars(const std::string& p){
    std::ifstream f(p);
    std::map<std::string,std::string> m;
    std::string l;
    while(std::getline(f,l)){
        l=trim(l);
        if(l.empty()||l[0]=='#')continue;
        size_t pos=l.find('=');
        if(pos==std::string::npos)continue;
        std::string k=trim(l.substr(0,pos));
        std::string v=trim(l.substr(pos+1));
        m[k]=v;
    }
    return m;
}

int main(){
    auto vars=readVars("esa.conf");
    std::string tpl=readFile("esa_wg.conf");
    for(auto& kv:vars) replaceAll(tpl,kv.first,kv.second);
    std::filesystem::create_directories("/etc/wireguard");
    std::string out="/etc/wireguard/esa.conf";
    writeFile(out,tpl);
    chmod(out.c_str(),0600);
}