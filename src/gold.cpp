#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
namespace fs=std::filesystem;
const char* VERSION="0.2.0-dev";
struct Err:std::runtime_error{using runtime_error::runtime_error;};
struct V{enum K{N,S,B,NIL}k=N;double n=0;std::string s;bool b=false;std::string str()const{if(k==S)return s;if(k==B)return b?"true":"false";if(k==N){std::ostringstream o;o<<n;return o.str();}return "nil";}bool yes()const{return k==B?b:k==N?n!=0:k==S?!s.empty():false;}};
struct T{std::string x;int line;};
std::vector<T> lex(const std::string&s){std::vector<T>v;int l=1;for(size_t i=0;i<s.size();){char c=s[i];if(c=='\n'){l++;i++;continue;}if(isspace((unsigned char)c)){i++;continue;}if(c=='/'&&i+1<s.size()&&s[i+1]=='/'){while(i<s.size()&&s[i]!='\n')i++;continue;}if(c=='"'){i++;std::string z;while(i<s.size()&&s[i]!='"'){if(s[i]=='\\'&&i+1<s.size()){i++;char q=s[i++];z+=q=='n'?'\n':q=='t'?'\t':q;}else z+=s[i++];}if(i==s.size())throw Err("Unclosed string");i++;v.push_back({"@"+z,l});continue;}if(isalnum((unsigned char)c)||c=='_'){size_t a=i++;while(i<s.size()&&(isalnum((unsigned char)s[i])||s[i]=='_'))i++;v.push_back({s.substr(a,i-a),l});continue;}std::string op(1,c);i++;if(i<s.size()&&((c=='='&&s[i]=='=')||(c=='!'&&s[i]=='=')||(c=='<'&&s[i]=='=')||(c=='>'&&s[i]=='=')||(c=='&'&&s[i]=='&')||(c=='|'&&s[i]=='|')))op+=s[i++];v.push_back({op,l});}v.push_back({"<eof>",l});return v;}
class VM{std::vector<T>t;size_t p=0;std::map<std::string,V>vars;int asserts=0;T cur(){return t[p];}bool is(std::string x){return cur().x==x;}bool eat(std::string x){if(is(x)){p++;return true;}return false;}void need(std::string x){if(!eat(x))throw Err("Line "+std::to_string(cur().line)+": expected "+x+", got "+cur().x);}V val(double n){V v;v.n=n;return v;}V boolean(bool b){V v;v.k=V::B;v.b=b;return v;}V string(std::string s){V v;v.k=V::S;v.s=s;return v;}
V primary(){if(eat("(")){V v=expr();need(")");return v;}std::string x=cur().x;p++;if(x.size()&&x[0]=='@')return string(x.substr(1));if(x=="true")return boolean(true);if(x=="false")return boolean(false);if(x.size()&&isdigit((unsigned char)x[0]))return val(std::stod(x));if(vars.count(x))return vars[x];throw Err("Unknown variable: "+x);}
V unary(){if(eat("!"))return boolean(!unary().yes());if(eat("-"))return val(-unary().n);return primary();}
V mul(){V a=unary();while(is("*")||is("/")||is("%")){std::string o=cur().x;p++;V b=unary();if((o=="/"||o=="%")&&b.n==0)throw Err("Division by zero");a=val(o=="*"?a.n*b.n:o=="/"?a.n/b.n:fmod(a.n,b.n));}return a;}
V add(){V a=mul();while(is("+")||is("-")){std::string o=cur().x;p++;V b=mul();if(o=="+"&&(a.k==V::S||b.k==V::S))a=string(a.str()+b.str());else a=val(a.n+(o=="+"?b.n:-b.n));}return a;}
V compare(){V a=add();while(is("==")||is("!=")||is("<")||is(">")||is("<=")||is(">=")){std::string o=cur().x;p++;V b=add();bool q=o=="=="?a.str()==b.str():o=="!="?a.str()!=b.str():o=="<"?a.n<b.n:o==">"?a.n>b.n:o=="<="?a.n<=b.n:a.n>=b.n;a=boolean(q);}return a;}
V expr(){return compare();}
void skip(){need("{");int d=1;while(d&&!is("<eof>")){if(eat("{"))d++;else if(eat("}"))d--;else p++;}}
void block(){need("{");while(!is("}")&&!is("<eof>"))stmt();need("}");}
void stmt(){if(eat("let")||eat("var")){std::string n=cur().x;p++;need("=");vars[n]=expr();eat(";");return;}if(eat("print")||eat("println")){bool nl=t[p-1].x=="println";need("(");V v=expr();need(")");eat(";");std::cout<<v.str()<<(nl?"\n":"");return;}if(eat("assert")){V v=expr();eat(";");asserts++;if(!v.yes())throw Err("Assertion failed near line "+std::to_string(cur().line));return;}if(eat("if")){need("(");bool b=expr().yes();need(")");if(b){block();if(eat("else"))skip();}else{skip();if(eat("else"))block();}return;}if(eat("gc")){need(".");need("collect");need("(");need(")");eat(";");std::cout<<"GOLD GC checkpoint reached (collector is planned, not active yet).\n";return;}throw Err("Unsupported statement at line "+std::to_string(cur().line)+": "+cur().x);}
public:VM(std::string s):t(lex(s)){}int run(){while(!is("<eof>")){if(eat("fun")){need("main");need("(");need(")");block();}else stmt();}return asserts;}};
std::string read(fs::path p){std::ifstream f(p);if(!f)throw Err("Cannot read "+p.string());std::ostringstream s;s<<f.rdbuf();return s.str();}
void runfile(fs::path p){VM vm(read(p));vm.run();}
fs::path selfpath(){char b[32768];DWORD n=GetModuleFileNameA(nullptr,b,(DWORD)sizeof(b));if(!n||n>=sizeof(b))throw Err("Cannot locate GOLD runtime executable.");return fs::path(std::string(b,n));}
void buildfile(fs::path p){std::string source=read(p);VM check(source);check.run();fs::path out=p;out.replace_extension(".exe");fs::path self=selfpath();fs::copy_file(self,out,fs::copy_options::overwrite_existing);std::ofstream f(out,std::ios::binary|std::ios::app);if(!f)throw Err("Cannot write output executable: "+out.string());const char magic[8]={'G','O','L','D','E','X','E','1'};uint64_t len=(uint64_t)source.size();f.write(source.data(),(std::streamsize)source.size());f.write((const char*)&len,sizeof(len));f.write(magic,sizeof(magic));f.close();if(!f)throw Err("Failed to finish executable.");std::cout<<"Built standalone executable "<<out<<"\n";}
void tests(fs::path only={}){int n=0,ok=0;auto one=[&](fs::path p){n++;try{VM vm(read(p));int a=vm.run();ok++;std::cout<<"PASS "<<p.filename().string()<<" ("<<a<<" assertions)\n";}catch(std::exception&x){std::cout<<"FAIL "<<p<<": "<<x.what()<<"\n";}};if(!only.empty())one(only);else for(auto&e:fs::recursive_directory_iterator(fs::current_path()))if(e.is_regular_file()&&e.path().string().size()>=7&&e.path().string().substr(e.path().string().size()-7)==".g.test")one(e.path());std::cout<<ok<<"/"<<n<<" test files passed.\n";if(!n||n!=ok)throw Err("Tests failed.");}
std::string metaField(const std::string& s,const std::string& key,const std::string& fallback=""){std::regex r("\\\""+key+"\\\"\\s*:\\s*\\\"([^\\\"\\\\]*)\\\"");std::smatch m;return std::regex_search(s,m,r)?m[1].str():fallback;}
std::vector<std::string> metaArray(const std::string& s,const std::string& key){std::regex r("\\\""+key+"\\\"\\s*:\\s*\\[([^\\]]*)\\]");std::smatch m;if(!std::regex_search(s,m,r))return {};std::string body=m[1].str();std::regex q("\\\"([^\\\"]*)\\\"");std::vector<std::string> out;for(std::sregex_iterator i(body.begin(),body.end(),q),e;i!=e;++i)out.push_back((*i)[1].str());return out;}
bool safeMetaPath(const std::string& s,fs::path& p){p=fs::u8path(s);if(s.empty()||p.is_absolute()||p.has_root_name())return false;for(auto& x:p)if(x==".."||x==".")return false;return true;}
void project(fs::path p,bool del,bool dry){
 std::string s=read(p),name=metaField(s,"name"),version=metaField(s,"version","0.1.0"),type=metaField(s,"type","application"),description=metaField(s,"description","A GOLD project."),author=metaField(s,"author"),license=metaField(s,"license","MIT"),entry=metaField(s,"entry","src/main.g");
 if(name.empty()||!std::regex_match(name,std::regex("[A-Za-z0-9_-]+")))throw Err(".meta: name must use letters, numbers, _ or -.");
 if(type!="application"&&type!="library")throw Err(".meta: type must be application or library.");
 fs::path ep;if(!safeMetaPath(entry,ep))throw Err(".meta: entry must be a safe relative path.");
 fs::path root(name);if(fs::exists(root))throw Err("Project already exists: "+name);
 auto dirs=metaArray(s,"directories"),deps=metaArray(s,"dependencies");std::vector<fs::path> safeDirs;
 for(auto& d:dirs){fs::path q;if(!safeMetaPath(d,q))throw Err(".meta: unsafe directory: "+d);safeDirs.push_back(q);}
 std::cout<<(dry?"Would create ":"Creating ")<<name<<" ("<<type<<" "<<version<<")\n";
 std::cout<<"  entry: "<<ep.generic_string()<<"\n  extra directories: "<<safeDirs.size()<<"\n  dependencies: "<<deps.size()<<"\n";
 if(dry)return;
 fs::create_directories(root);
 try{
  fs::create_directories((root/ep).parent_path());for(auto& d:safeDirs)fs::create_directories(root/d);
  if(type=="application")std::ofstream(root/ep)<<"fun main() {\n    println(\"Hello from "<<name<<"!\")\n}\n";
  else std::ofstream(root/ep)<<"// "<<name<<" GOLD library\n";
  std::ofstream(root/"README.md")<<"# "<<name<<"\n\n"<<description<<"\n\nVersion: "<<version<<"\nType: "<<type<<"\n"<<(author.empty()?"":"Author: "+author+"\n")<<"License: "<<license<<"\n\n## Entry point\n\n"<<ep.generic_string()<<"\n";
  std::ofstream(root/".gitignore")<<"*.exe\n*.obj\n.gold-cache/\n";
  std::ofstream(root/"gold.project")<<"{\n  \"name\": \""<<name<<"\",\n  \"version\": \""<<version<<"\",\n  \"type\": \""<<type<<"\",\n  \"entry\": \""<<ep.generic_string()<<"\"\n}\n";
  std::ofstream(root/"project.meta")<<s;
  if(!deps.empty()){fs::create_directories(root/"packages");std::ofstream f(root/"packages"/"dependencies.txt");for(auto& d:deps)f<<d<<"\n";}
  if(del)fs::remove(p);
 }catch(...){std::error_code ec;fs::remove_all(root,ec);throw;}
 std::cout<<"Created project "<<name<<"\n";
}
void gpkg(int c,char**v){if(c<3)throw Err("gpkg add|remove|update ...");std::string a=v[2];fs::create_directories("packages");if(a=="update"){std::cout<<"No remote registry configured yet; no packages changed.\n";return;}for(int i=3;i<c;i++){fs::path p=v[i],d=fs::path("packages")/p.filename();if(p.extension()!=".g"&&p.extension()!=".dll")throw Err("Only .g and .dll libraries are accepted.");if(a=="add"){if(!fs::exists(p))throw Err("Local package not found: "+p.string());fs::copy_file(p,d,fs::copy_options::overwrite_existing);std::cout<<"Installed "<<p.filename()<<"\n";}else if(a=="remove"){if(fs::exists(d)){fs::remove(d);std::cout<<"Removed "<<p.filename()<<"\n";}}else throw Err("Unknown gpkg command.");}}
int main(int c,char**v){try{if(c<2){fs::path self=selfpath();std::ifstream f(self,std::ios::binary);f.seekg(0,std::ios::end);std::streamoff size=f.tellg();if(size>=16){char magic[8];f.seekg(size-8);f.read(magic,8);if(std::string(magic,8)=="GOLDEXE1"){uint64_t len=0;f.seekg(size-16);f.read((char*)&len,8);if(len>(uint64_t)(size-16))throw Err("Corrupt embedded GOLD program.");std::string source((size_t)len,'\0');f.seekg(size-16-(std::streamoff)len);f.read(source.data(),(std::streamsize)len);VM vm(source);vm.run();return 0;}}std::cout<<"GOLD "<<VERSION<<"\n";return 0;}std::string a=v[1];if(a=="version"){std::cout<<VERSION<<"\n";return 0;}if(a=="run"&&c==3)runfile(v[2]);else if(a=="build"&&c==3)buildfile(v[2]);else if(a=="Test")tests(c>=3?fs::path(v[2]):fs::path());else if(a=="new"&&c>=3){bool del=false,dry=false;for(int i=3;i<c;i++){std::string f=v[i];if(f=="--del")del=true;else if(f=="--dry-run")dry=true;else throw Err("Unknown gold new option: "+f);}project(v[2],del,dry);}else if(a=="gpkg")gpkg(c,v);else if(a=="help"||a=="--help")std::cout<<"gold run FILE.g | build FILE.g | Test | new FILE.meta [--del] | version\ngpkg add/remove/update ...\n";else throw Err("Invalid command. Run gold help.");return 0;}catch(std::exception&e){std::cerr<<"GOLD ERROR: "<<e.what()<<"\n";return 1;}}