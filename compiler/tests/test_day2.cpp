#include "compilerx.h"
#include <cassert>
#include <iostream>
static void ok(const std::string& s){auto a=cx::parse(cx::lex(s,"t.cx"),s,"t.cx");cx::semanticCheck(*a,s,"t.cx");}
static void bad(const std::string& s){bool t=false;try{ok(s);}catch(cx::Diag&){t=true;}assert(t);}
int main(){
 ok("fn main() -> int { let x: int = 1; { let x: int = 2; } return x; }"); // shadowing
 bad("fn main() -> int { return y; }");
 bad("fn main() -> int { let x: bool = 1; return 0; }");
 bad("fn main() -> int { let x: int = 1; let x: int = 2; return x; }");
 bad("fn f(a: int) -> int { if a > 0 { return 1; } } fn main() -> int { return f(1); }");
 bad("fn main() -> int { if 1 { return 1; } return 0; }");
 bad("fn main() -> int { return true && 1; }");
 bad("fn main() -> int { return nosuch(1); }");
 auto a=cx::parse(cx::lex("fn main() -> int { print(1/0); return 0; }","t.cx"),"x","t.cx");
 std::string ir=cx::emitLLVM(*a); assert(ir.find("define i32 @main")!=std::string::npos);
 assert(ir.find("divtrap")!=std::string::npos);
 std::cout<<"all day2 semantic/codegen tests passed\n";
}
