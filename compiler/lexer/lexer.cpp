
#include "compilerx.h"
#include <cctype>
#include <unordered_set>
namespace cx{
std::vector<Token> lex(const std::string& s,const std::string& file){
 std::vector<Token> out; int line=1,col=1; size_t i=0;
 auto lines=[&]{int l=1; size_t st=0; for(size_t j=0;j<s.size()&&l<line;j++) if(s[j]=='\n'){l++;st=j+1;} size_t en=s.find('\n',st); return s.substr(st,en==std::string::npos?std::string::npos:en-st);};
 std::unordered_set<std::string> kw={"fn","let","if","else","while","return","true","false","int","bool","void"};
 while(i<s.size()){
  char c=s[i];
  if(c=='\n'){line++;col=1;i++;continue;}
  if(isspace((unsigned char)c)){col++;i++;continue;}
  if(c=='/'&&i+1<s.size()&&s[i+1]=='/'){while(i<s.size()&&s[i]!='\n')i++;continue;}
  Loc loc{line,col};
  if(isalpha((unsigned char)c)||c=='_'){size_t st=i;while(i<s.size()&&(isalnum((unsigned char)s[i])||s[i]=='_')){i++;col++;}auto w=s.substr(st,i-st);out.push_back({kw.count(w)?w:"IDENT",w,loc});continue;}
  if(isdigit((unsigned char)c)){size_t st=i;while(i<s.size()&&isdigit((unsigned char)s[i])){i++;col++;}out.push_back({"INT",s.substr(st,i-st),loc});continue;}
  std::string two=s.substr(i,2);
  if(two=="->"||two=="=="||two=="!="||two=="<="||two==">="||two=="&&"||two=="||"){out.push_back({two,two,loc});i+=2;col+=2;continue;}
  if(std::string("+-*/%<>=!(){};,:" ).find(c)!=std::string::npos){out.push_back({std::string(1,c),std::string(1,c),loc});i++;col++;continue;}
  throw Diag(std::string("invalid token '")+c+"'",loc,file,lines());
 }
 out.push_back({"EOF","",{line,col}}); return out;
}}
