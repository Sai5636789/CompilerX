#include "compilerx.h"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <sys/wait.h>
#include <unistd.h>
namespace cx {
static int runQuiet(const std::vector<std::string>& args, std::string* capture=nullptr){
 int pipefd[2]={-1,-1}; if(capture&&pipe(pipefd)!=0)return 127;
 pid_t pid=fork();
 if(pid==0){ if(capture){dup2(pipefd[1],1);close(pipefd[0]);close(pipefd[1]);}
  std::vector<char*> a; for(auto&s:args)a.push_back(const_cast<char*>(s.c_str())); a.push_back(nullptr);
  execvp(a[0],a.data()); _exit(127); }
 if(capture){close(pipefd[1]); char b[4096]; ssize_t n; while((n=read(pipefd[0],b,sizeof b))>0)capture->append(b,n); close(pipefd[0]);}
 int st=0; waitpid(pid,&st,0); return WIFEXITED(st)?WEXITSTATUS(st):128+(WIFSIGNALED(st)?WTERMSIG(st):0);
}
static double median(std::vector<double> v){ if(v.empty())return 0; std::sort(v.begin(),v.end()); size_t m=v.size()/2; return v.size()%2?v[m]:(v[m-1]+v[m])/2; }
// Real comparison: same LLVM IR compiled by clang at -O0..-O3, each binary
// run `runs` times; reports measured compile time, sizes, median wall time,
// and whether stdout/exit agree across levels. No perf counters (perf absent
// in this VM) and no invented numbers: short programs are dominated by
// process startup, which the JSON notes explicitly.
std::string compareOptimizationJson(const std::string& ir,const std::string& source,int runs){
 if(runs<1)runs=1; if(runs>50)runs=50;
 std::string base="/tmp/compilerx-compare-"+std::to_string(getpid());
 std::string ll=base+".ll"; {std::ofstream f(ll); f<<ir;}
 struct R{std::string level,out; int rc=1,exitCode=1; double compileMs=0,runMedianMs=0,runMinMs=0; long binBytes=0,asmBytes=0;};
 std::vector<R> rs;
 for(std::string lvl:{"-O0","-O1","-O2","-O3"}){
  R r; r.level=lvl; std::string bin=base+lvl+".bin", asmF=base+lvl+".s";
  auto t0=std::chrono::steady_clock::now();
  r.rc=runQuiet({"clang",lvl,ll,"-o",bin});
  r.compileMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
  if(r.rc==0){
   runQuiet({"clang",lvl,"-S",ll,"-o",asmF});
   std::error_code ec; r.binBytes=(long)std::filesystem::file_size(bin,ec); r.asmBytes=(long)std::filesystem::file_size(asmF,ec);
   std::vector<double> times;
   for(int i=0;i<runs;i++){ std::string out; auto s=std::chrono::steady_clock::now();
    int rc=runQuiet({bin},&out);
    times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-s).count());
    if(i==0){r.out=out;r.exitCode=rc;} }
   r.runMedianMs=median(times); r.runMinMs=*std::min_element(times.begin(),times.end());
  }
  unlink(bin.c_str()); unlink(asmF.c_str()); rs.push_back(r);
 }
 unlink(ll.c_str());
 bool preserved=true; for(size_t i=1;i<rs.size();i++) if(rs[i].rc!=0||rs[i].out!=rs[0].out||rs[i].exitCode!=rs[0].exitCode)preserved=false;
 std::ostringstream o;
 o<<"{\"schema\":\"compilerx.compare/1\",\"source\":\""<<jsonEscape(source)
  <<"\",\"backend\":\"clang/LLVM -O0..-O3 on emitted IR\",\"runs_per_level\":"<<runs
  <<",\"semantics_preserved\":"<<(preserved?"true":"false")
  <<",\"note\":\"wall time includes process startup; use a loop-heavy program and more runs for meaningful deltas. No perf counters: perf is unavailable in this VM.\""
  <<",\"levels\":[";
 for(size_t i=0;i<rs.size();i++){auto&r=rs[i]; if(i)o<<",";
  o<<"{\"level\":\""<<r.level<<"\",\"compile_ok\":"<<(r.rc==0?"true":"false")
   <<",\"compile_ms\":"<<r.compileMs<<",\"binary_bytes\":"<<r.binBytes<<",\"asm_bytes\":"<<r.asmBytes
   <<",\"run_median_ms\":"<<r.runMedianMs<<",\"run_min_ms\":"<<r.runMinMs
   <<",\"exit_code\":"<<r.exitCode<<",\"stdout\":\""<<jsonEscape(r.out)<<"\"}";}
 o<<"]}";
 return o.str();
}
}
