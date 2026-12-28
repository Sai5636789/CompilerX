#include "compilerx.h"
#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <sstream>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>

namespace cx {
static std::string slurp(const std::string& p){std::ifstream f(p);std::stringstream s;s<<f.rdbuf();return s.str();}
static std::string trim(std::string s){while(!s.empty()&&(s.back()=='\n'||s.back()=='\r'||s.back()==' '))s.pop_back();size_t i=s.find_first_not_of(" \t");return i==std::string::npos?"":s.substr(i);}
static bool onPath(const char* prog){const char* p=getenv("PATH");if(!p)return false;std::stringstream ss(p);std::string d;while(std::getline(ss,d,':'))if(access((d+"/"+prog).c_str(),X_OK)==0)return true;return false;}
std::string jsonEscape(const std::string& s){std::string o;for(char c:s){if(c=='"')o+="\\\"";else if(c=='\\')o+="\\\\";else if(c=='\n')o+="\\n";else if(c=='\r')o+="\\r";else if(c=='\t')o+="\\t";else if((unsigned char)c<0x20){char b[8];snprintf(b,8,"\\u%04x",c);o+=b;}else o+=c;}return o;}

Capabilities capabilities(){
 Capabilities c; utsname u{}; if(uname(&u)==0){c.kernel=u.release;c.arch=u.machine;}
 c.btfVmlinux=access("/sys/kernel/btf/vmlinux",R_OK)==0;
 c.bpffs=access("/sys/fs/bpf",F_OK)==0;
 c.unprivilegedBpfDisabled=trim(slurp("/proc/sys/kernel/unprivileged_bpf_disabled"));
 c.perfEventParanoid=trim(slurp("/proc/sys/kernel/perf_event_paranoid"));
 c.strace=onPath("strace"); c.perf=onPath("perf"); c.bpftool=onPath("bpftool"); c.bpftrace=onPath("bpftrace");
 c.libbpfHeaders=access("/usr/include/bpf/libbpf.h",R_OK)==0;
 // Genuine probe: BPF_MAP_CREATE (array map). Success => eBPF usable; EPERM => blocked here.
 struct{unsigned type,key,val,max,flags; unsigned char pad[120];} attr{};
 attr.type=2;attr.key=4;attr.val=8;attr.max=1;
 long fd=syscall(SYS_bpf,0,&attr,sizeof(attr));
 if(fd>=0){c.ebpfUsable=true;close((int)fd);}
 else{c.ebpfUsable=false;c.ebpfBlocker=std::string("bpf(BPF_MAP_CREATE) failed: ")+strerror(errno);}
 return c;
}
std::string capabilitiesJson(const Capabilities& c){
 std::ostringstream o;o<<"{\"kernel\":\""<<jsonEscape(c.kernel)<<"\",\"arch\":\""<<jsonEscape(c.arch)
  <<"\",\"ebpf_usable\":"<<(c.ebpfUsable?"true":"false")
  <<",\"ebpf_blocker\":\""<<jsonEscape(c.ebpfBlocker)<<"\""
  <<",\"btf_vmlinux\":"<<(c.btfVmlinux?"true":"false")
  <<",\"bpffs_mounted\":"<<(c.bpffs?"true":"false")
  <<",\"unprivileged_bpf_disabled\":\""<<jsonEscape(c.unprivilegedBpfDisabled)<<"\""
  <<",\"perf_event_paranoid\":\""<<jsonEscape(c.perfEventParanoid)<<"\""
  <<",\"tools\":{\"strace\":"<<(c.strace?"true":"false")<<",\"perf\":"<<(c.perf?"true":"false")
  <<",\"bpftool\":"<<(c.bpftool?"true":"false")<<",\"bpftrace\":"<<(c.bpftrace?"true":"false")
  <<",\"libbpf_headers\":"<<(c.libbpfHeaders?"true":"false")<<"}}";
 return o.str();
}

std::vector<SyscallStat> parseStraceSummary(const std::string& text){
 std::vector<SyscallStat> out; std::stringstream ss(text); std::string line;
 while(std::getline(ss,line)){
  if(line.find("syscall")!=std::string::npos||line.find("------")!=std::string::npos)continue;
  std::stringstream ls(line); double pct=0,secs=0; long usec=0,calls=0,errs=0; std::string name;
  if(!(ls>>pct>>secs>>usec>>calls))continue;
  std::string rest; std::getline(ls,rest); rest=trim(rest);
  // rest is "[errors] name" or "name"
  std::stringstream rs(rest); std::string a,b; rs>>a; if(rs>>b){errs=atol(a.c_str());name=b;}else name=a;
  if(name.empty()||name=="total")continue;
  out.push_back({name,calls,errs,secs});
 }
 std::sort(out.begin(),out.end(),[](auto&x,auto&y){return x.calls>y.calls;});
 return out;
}

struct RunResult{int exitCode=1;std::string out;double wallMs=0;long maxRssKb=0,minFlt=0,majFlt=0,nvcsw=0,nivcsw=0;double userMs=0,sysMs=0;long sampledPeakRssKb=0;int procSamples=0;};
static RunResult runCapture(const std::vector<std::string>& args,bool sampleProc){
 RunResult r; int pipefd[2]; if(pipe(pipefd)!=0)return r;
 auto t0=std::chrono::steady_clock::now();
 pid_t pid=fork();
 if(pid==0){dup2(pipefd[1],1);close(pipefd[0]);close(pipefd[1]);
  std::vector<char*> a;for(auto&s:args)a.push_back(const_cast<char*>(s.c_str()));a.push_back(nullptr);
  execvp(a[0],a.data());_exit(127);}
 close(pipefd[1]);
 std::thread sampler;
 if(sampleProc)sampler=std::thread([&]{
   std::string p="/proc/"+std::to_string(pid)+"/status";
   while(access(p.c_str(),F_OK)==0){std::string s=slurp(p);auto i=s.find("VmRSS:");
     if(i!=std::string::npos){long kb=atol(s.c_str()+i+6);r.sampledPeakRssKb=std::max(r.sampledPeakRssKb,kb);r.procSamples++;}
     usleep(200);}});
 char buf[4096]; ssize_t n; while((n=read(pipefd[0],buf,sizeof(buf)))>0)r.out.append(buf,n);
 close(pipefd[0]);
 int status=0; struct rusage ru{}; wait4(pid,&status,0,&ru);
 if(sampler.joinable())sampler.join();
 r.wallMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
 r.exitCode=WIFEXITED(status)?WEXITSTATUS(status):128+(WIFSIGNALED(status)?WTERMSIG(status):0);
 r.maxRssKb=ru.ru_maxrss;r.minFlt=ru.ru_minflt;r.majFlt=ru.ru_majflt;r.nvcsw=ru.ru_nvcsw;r.nivcsw=ru.ru_nivcsw;
 r.userMs=ru.ru_utime.tv_sec*1000.0+ru.ru_utime.tv_usec/1000.0;
 r.sysMs=ru.ru_stime.tv_sec*1000.0+ru.ru_stime.tv_usec/1000.0;
 return r;
}

// Collector: runs the compiled binary plain (rusage + procfs sampling) and,
// when available, under `strace -c` for real syscall counts. This is the
// labeled fallback backend -- it is NOT eBPF.
std::string profileBinaryJson(const std::string& binary,const std::string& source,bool useStrace){
 Capabilities c=capabilities();
 RunResult plain=runCapture({binary},true);
 std::vector<SyscallStat> sys; bool straceRan=false; long totalCalls=0;
 if(useStrace&&c.strace){
  std::string tf="/tmp/compilerx-strace-"+std::to_string(getpid())+".txt";
  RunResult sr=runCapture({"strace","-f","-c","-o",tf,binary},false);
  (void)sr; std::string txt=slurp(tf); unlink(tf.c_str());
  sys=parseStraceSummary(txt); straceRan=!sys.empty();
  for(auto&s:sys)totalCalls+=s.calls;
 }
 std::ostringstream o;
 o<<"{\"schema\":\"compilerx.profile/1\",\"source\":\""<<jsonEscape(source)
  <<"\",\"backend\":\"procfs+rusage"<<(straceRan?"+strace":"")<<" (fallback, NOT eBPF)\""
  <<",\"capabilities\":"<<capabilitiesJson(c)
  <<",\"run\":{\"exit_code\":"<<plain.exitCode<<",\"stdout\":\""<<jsonEscape(plain.out)
  <<"\",\"wall_ms\":"<<plain.wallMs<<",\"user_ms\":"<<plain.userMs<<",\"sys_ms\":"<<plain.sysMs
  <<",\"max_rss_kb\":"<<plain.maxRssKb<<",\"minor_faults\":"<<plain.minFlt
  <<",\"major_faults\":"<<plain.majFlt<<",\"voluntary_ctx_switches\":"<<plain.nvcsw
  <<",\"involuntary_ctx_switches\":"<<plain.nivcsw
  <<",\"procfs_sampled_peak_rss_kb\":"<<plain.sampledPeakRssKb
  <<",\"procfs_samples\":"<<plain.procSamples<<"}"
  <<",\"syscalls\":{\"source\":\""<<(straceRan?"strace -f -c":"unavailable")<<"\",\"total_calls\":"<<totalCalls<<",\"by_name\":[";
 for(size_t i=0;i<sys.size();i++){if(i)o<<",";o<<"{\"name\":\""<<jsonEscape(sys[i].name)<<"\",\"calls\":"<<sys[i].calls<<",\"errors\":"<<sys[i].errors<<",\"seconds\":"<<sys[i].seconds<<"}";}
 o<<"]}}";
 return o.str();
}
}
