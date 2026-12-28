#include "compilerx.h"
#include <cassert>
#include <iostream>
int main(){
 // strace -c summary parsing (real format captured from strace on this VM)
 std::string sample=
 "% time     seconds  usecs/call     calls    errors syscall\n"
 "------ ----------- ----------- --------- --------- ----------------\n"
 "  0.00    0.000000           0         8           mmap\n"
 "  0.00    0.000000           0         1         1 access\n"
 "  0.00    0.000000           0         2           openat\n"
 "------ ----------- ----------- --------- --------- ----------------\n"
 "100.00    0.000000           0        11         1 total\n";
 auto v=cx::parseStraceSummary(sample);
 assert(v.size()==3);
 assert(v[0].name=="mmap"&&v[0].calls==8);
 assert(v[1].name=="openat"&&v[1].calls==2);
 assert(v[2].name=="access"&&v[2].errors==1);
 // capability probe runs and reports honestly either way
 auto c=cx::capabilities();
 assert(!c.kernel.empty()&&!c.arch.empty());
 if(!c.ebpfUsable)assert(!c.ebpfBlocker.empty());
 std::string j=cx::capabilitiesJson(c);
 assert(j.find("ebpf_usable")!=std::string::npos);
 assert(cx::jsonEscape("a\"b\n")=="a\\\"b\\n");
 std::cout<<"day3 tests passed (ebpf_usable="<<c.ebpfUsable<<")\n";
}
