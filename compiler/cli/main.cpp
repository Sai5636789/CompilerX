#include "compilerx.h"
#include <iostream>
#include <fstream>
#include <unistd.h>
#include <sys/wait.h>
#include <csignal>
static int runCmd(std::vector<std::string> args,int timeoutSec=0){
 pid_t pid=fork(); if(pid==0){std::vector<char*> a;for(auto&s:args)a.push_back(s.data());a.push_back(nullptr);execvp(a[0],a.data());_exit(127);}
 int status=0,waited=0;
 while(true){if(waitpid(pid,&status,WNOHANG)==pid)break;
  if(timeoutSec&&waited>=timeoutSec*10){kill(pid,SIGKILL);waitpid(pid,&status,0);std::cerr<<"error: timed out\n";return 124;}
  usleep(100000);waited++;}
 return WIFEXITED(status)?WEXITSTATUS(status):1;
}
int main(int argc,char**argv){
 if(argc>=2&&std::string(argv[1])=="doctor"){auto c=cx::capabilities();std::cout<<cx::capabilitiesJson(c)<<"\n";std::cerr<<"eBPF: "<<(c.ebpfUsable?"usable":("blocked: "+c.ebpfBlocker))<<"\nfallback backend: procfs+rusage"<<(c.strace?"+strace":"")<<" (NOT eBPF)\n";return 0;}
 if(argc<3){std::cerr<<"usage: compilerx <tokens|ast|check|ir|asm|compile|run|profile|compare|doctor> file.cx [--json] [-O0..-O3] [-o out] [--no-strace] [--runs N]\n";return 2;}
 std::string cmd=argv[1],file=argv[2],opt="-O0",out;
 for(int i=3;i<argc;i++){std::string a=argv[i];if(a.rfind("-O",0)==0)opt=a;else if(a=="-o"&&i+1<argc)out=argv[++i];}
 try{auto src=cx::readFile(file);auto toks=cx::lex(src,file);
  if(cmd=="tokens"){for(auto&t:toks)std::cout<<t.loc.line<<":"<<t.loc.col<<" "<<t.type<<" "<<t.lexeme<<"\n";return 0;}
  auto ast=cx::parse(toks,src,file);
  if(cmd=="ast"){if(argc>3&&std::string(argv[3])=="--json")std::cout<<cx::astJson(*ast)<<"\n";else cx::printTree(*ast);return 0;}
  cx::semanticCheck(*ast,src,file);
  if(cmd=="check"){std::cout<<"ok: "<<file<<" parsed + type-checked ("<<ast->kids.size()<<" functions)\n";return 0;}
  bool noStrace=false;for(int i=3;i<argc;i++)if(std::string(argv[i])=="--no-strace")noStrace=true;
  bool hasMain=false;for(auto&f:ast->kids)if(f->name=="main"&&f->type=="int"&&f->kids.size()==1)hasMain=true;
  if(!hasMain){std::cerr<<"error: program needs fn main() -> int\n";return 1;}
  std::string ir=cx::emitLLVM(*ast);
  if(cmd=="compare"){int runs=5;for(int i=3;i+1<argc;i++)if(std::string(argv[i])=="--runs")runs=atoi(argv[i+1]);
   std::cout<<cx::compareOptimizationJson(ir,file,runs)<<"\n";return 0;}
  if(cmd=="ir"){std::cout<<ir;return 0;}
  if(cmd=="compile"||cmd=="asm"||cmd=="run"||cmd=="profile"){
   std::string ll="/tmp/compilerx-"+std::to_string(getpid())+".ll";{std::ofstream f(ll);f<<ir;}
   std::string target=out.empty()?(cmd=="asm"?"out.s":"a.out"):out;
   if(cmd=="run"||cmd=="profile")target="/tmp/compilerx-"+std::to_string(getpid())+".bin";
   auto args=cmd=="asm"?std::vector<std::string>{"clang",opt,"-S",ll,"-o",target}:std::vector<std::string>{"clang",opt,ll,"-o",target};
   int rc=runCmd(args);unlink(ll.c_str());
   if(rc!=0){std::cerr<<"error: clang/LLVM codegen failed\n";return rc;}
   if(cmd=="run"){rc=runCmd({target},5);unlink(target.c_str());return rc;}
   if(cmd=="profile"){std::cout<<cx::profileBinaryJson(target,file,!noStrace)<<"\n";unlink(target.c_str());return 0;}
   std::cout<<"wrote "<<target<<" ("<<opt<<")\n";return 0;}
  std::cerr<<"unknown command "<<cmd<<"\n";return 2;
 }catch(cx::Diag& d){std::cerr<<"error: "<<d.what()<<"\n  "<<d.file<<":"<<d.loc.line<<":"<<d.loc.col<<"\n\n  "<<d.lineText<<"\n  "<<std::string(std::max(0,d.loc.col-1),' ')<<"^\n";return 1;}
 catch(std::exception& e){std::cerr<<"error: "<<e.what()<<"\n";return 1;}
}
