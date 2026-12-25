
#include "compilerx.h"
#include <iostream>
int main(int argc,char**argv){
 if(argc<3){std::cerr<<"usage: compilerx <tokens|ast|check> file.cx [--json]\n";return 2;}
 std::string cmd=argv[1],file=argv[2];
 try{auto src=cx::readFile(file); auto toks=cx::lex(src,file);
  if(cmd=="tokens"){for(auto&t:toks)std::cout<<t.loc.line<<":"<<t.loc.col<<" "<<t.type<<" "<<t.lexeme<<"\n";return 0;}
  auto ast=cx::parse(toks,src,file);
  if(cmd=="ast"){ if(argc>3&&std::string(argv[3])=="--json") std::cout<<cx::astJson(*ast)<<"\n"; else cx::printTree(*ast); return 0;}
  if(cmd=="check"){std::cout<<"ok: "<<file<<" parsed ("<<ast->kids.size()<<" functions)\n";return 0;}
  std::cerr<<"unknown command "<<cmd<<"\n";return 2;
 }catch(cx::Diag& d){std::cerr<<"error: "<<d.what()<<"\n  "<<d.file<<":"<<d.loc.line<<":"<<d.loc.col<<"\n\n  "<<d.lineText<<"\n  "<<std::string(std::max(0,d.loc.col-1),' ')<<"^\n";return 1;}
 catch(std::exception& e){std::cerr<<"error: "<<e.what()<<"\n";return 1;}
}
