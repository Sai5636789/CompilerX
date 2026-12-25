
#include "compilerx.h"
#include <cassert>
#include <iostream>
static std::unique_ptr<cx::Node> p(const std::string& s){return cx::parse(cx::lex(s,"t.cx"),s,"t.cx");}
int main(){
 auto t=cx::lex("fn main() -> int { return 1 + 2 * 3; } // c","t.cx"); assert(t.size()>10);
 auto a=p("fn f(n: int) -> int { if n <= 1 { return 1; } return n * f(n - 1); } fn main() -> int { let r: int = f(10); print(r); return 0; }");
 assert(a->kids.size()==2); assert(cx::astJson(*a).find("FunctionCall")!=std::string::npos);
 auto b=p("fn main() -> int { let x: int = 0; while x < 10 && true { x = x + 1; } return x; }"); assert(b);
 bool threw=false; try{p("fn main() -> int { let x: int = ; }");}catch(cx::Diag&){threw=true;} assert(threw);
 threw=false; try{cx::lex("fn @","t.cx");}catch(cx::Diag&){threw=true;} assert(threw);
 std::cout<<"all frontend tests passed\n";
}
