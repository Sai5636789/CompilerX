#include "compilerx.h"
#include <cassert>
#include <iostream>
int main(){
 auto src=cx::readFile("examples/factorial.cx");
 auto ast=cx::parse(cx::lex(src,"examples/factorial.cx"),src,"examples/factorial.cx");
 cx::semanticCheck(*ast,src,"examples/factorial.cx");
 std::string j=cx::compareOptimizationJson(cx::emitLLVM(*ast),"examples/factorial.cx",3);
 for(auto s:{"compilerx.compare/1","\"-O0\"","\"-O1\"","\"-O2\"","\"-O3\"","semantics_preserved\":true","3628800","binary_bytes","run_median_ms"})
  assert(j.find(s)!=std::string::npos);
 std::cout<<"day4 compare ok\n"<<j<<"\n";
}
