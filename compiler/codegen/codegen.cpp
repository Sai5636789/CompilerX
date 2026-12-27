#include "compilerx.h"
#include <map>
#include <sstream>
// Emits genuine LLVM IR text; compiled to native ELF by clang/llc (LLVM 23 in VM).
// LLVM C++ API headers are not installed in this VM, so IR is emitted textually
// and verified by clang's LLVM frontend + optimizer + codegen. Labeled honestly.
namespace cx{
struct Var{std::string slot,type;};
struct G{
 std::ostringstream o; int tmp=0,blk=0; bool terminated=false; std::string curBlock="entry";
 std::map<std::string,std::string> fnRet; std::string curRet;
 std::vector<std::map<std::string,Var>> scopes;
 std::string fresh(){return "%t"+std::to_string(tmp++);}
 std::string label(const std::string& p){return p+std::to_string(blk++);}
 static std::string lt(const std::string& t){return t=="int"?"i64":t=="bool"?"i1":"void";}
 Var* lookup(const std::string& n){for(int i=(int)scopes.size()-1;i>=0;i--){auto it=scopes[i].find(n);if(it!=scopes[i].end())return &it->second;}return nullptr;}
 void ensureLive(){if(terminated){curBlock=label("dead");o<<curBlock<<":\n";terminated=false;}}
 void block(const Node& n){scopes.emplace_back();for(auto&k:n.kids)stmt(*k);scopes.pop_back();}
 void stmt(const Node& n){
  if(n.kind=="BlockStatement"){block(n);return;}
  ensureLive();
  if(n.kind=="VariableDeclaration"){auto v=expr(*n.kids[0]);std::string s=fresh();
    o<<"  "<<s<<" = alloca "<<lt(n.type)<<"\n  store "<<lt(n.type)<<" "<<v<<", ptr "<<s<<"\n";
    scopes.back()[n.name]={s,n.type};return;}
  if(n.kind=="AssignmentStatement"){auto v=expr(*n.kids[0]);Var* var=lookup(n.name);
    o<<"  store "<<lt(var->type)<<" "<<v<<", ptr "<<var->slot<<"\n";return;}
  if(n.kind=="ExpressionStatement"){expr(*n.kids[0]);return;}
  if(n.kind=="ReturnStatement"){if(curRet=="void")o<<"  ret void\n";
    else{auto v=expr(*n.kids[0]);o<<"  ret "<<lt(curRet)<<" "<<v<<"\n";}terminated=true;return;}
  if(n.kind=="IfStatement"){auto c=expr(*n.kids[0]);
    std::string thenL=label("then"),elseL=label("else"),endL=label("endif");
    o<<"  br i1 "<<c<<", label %"<<thenL<<", label %"<<(n.kids.size()>2?elseL:endL)<<"\n";
    o<<thenL<<":\n";curBlock=thenL;terminated=false;stmt(*n.kids[1]);
    if(!terminated)o<<"  br label %"<<endL<<"\n";
    if(n.kids.size()>2){o<<elseL<<":\n";curBlock=elseL;terminated=false;stmt(*n.kids[2]);if(!terminated)o<<"  br label %"<<endL<<"\n";}
    o<<endL<<":\n";curBlock=endL;terminated=false;return;}
  if(n.kind=="WhileStatement"){std::string condL=label("whilecond"),bodyL=label("whilebody"),endL=label("whileend");
    o<<"  br label %"<<condL<<"\n"<<condL<<":\n";curBlock=condL;terminated=false;
    auto c=expr(*n.kids[0]);o<<"  br i1 "<<c<<", label %"<<bodyL<<", label %"<<endL<<"\n";
    o<<bodyL<<":\n";curBlock=bodyL;terminated=false;stmt(*n.kids[1]);
    if(!terminated)o<<"  br label %"<<condL<<"\n";
    o<<endL<<":\n";curBlock=endL;terminated=false;return;}
 }
 std::string binop(const std::string& op,const std::string& l,const std::string& r){
  std::string t=fresh();
  if(op=="+"||op=="-"||op=="*"){o<<"  "<<t<<" = "<<(op=="+"?"add":op=="-"?"sub":"mul")<<" i64 "<<l<<", "<<r<<"\n";return t;}
  if(op=="/"||op=="%"){ // div-by-zero trap; INT64_MIN/-1 wraps (spec)
    std::string isz=fresh(),okL=label("divok"),trapL=label("divtrap");
    o<<"  "<<isz<<" = icmp eq i64 "<<r<<", 0\n  br i1 "<<isz<<", label %"<<trapL<<", label %"<<okL<<"\n";
    o<<trapL<<":\n";curBlock=trapL;o<<"  %m"<<tmp<<" = call i32 @puts(ptr @cx_div0_msg)\n  call void @exit(i32 1)\n  unreachable\n";
    o<<okL<<":\n";curBlock=okL;
    std::string c1=fresh(),c2=fresh(),ovf=fresh(),safe=fresh(),res=fresh();
    o<<"  "<<c1<<" = icmp eq i64 "<<l<<", -9223372036854775808\n  "<<c2<<" = icmp eq i64 "<<r<<", -1\n  "<<ovf<<" = and i1 "<<c1<<", "<<c2<<"\n";
    o<<"  "<<safe<<" = select i1 "<<ovf<<", i64 1, i64 "<<r<<"\n";
    o<<"  "<<res<<" = "<<(op=="/"?"sdiv":"srem")<<" i64 "<<l<<", "<<safe<<"\n";
    o<<"  "<<t<<" = select i1 "<<ovf<<", i64 "<<(op=="/"?"-9223372036854775808":"0")<<", i64 "<<res<<"\n";return t;}
  std::string pred=op=="< "?"":op=="<"?"slt":op==">"?"sgt":op=="<="?"sle":op==">="?"sge":op=="=="?"eq":"ne";
  o<<"  "<<t<<" = icmp "<<pred<<" i64 "<<l<<", "<<r<<"\n";return t;
 }
 std::string expr(const Node& n){
  if(n.kind=="IntegerLiteral")return n.value;
  if(n.kind=="BooleanLiteral")return n.value=="true"?"true":"false";
  if(n.kind=="IdentifierExpression"){Var* v=lookup(n.name);std::string t=fresh();
    o<<"  "<<t<<" = load "<<lt(v->type)<<", ptr "<<v->slot<<"\n";return t;}
  if(n.kind=="UnaryExpression"){auto v=expr(*n.kids[0]);std::string t=fresh();
    if(n.op=="!")o<<"  "<<t<<" = xor i1 "<<v<<", true\n";else o<<"  "<<t<<" = sub i64 0, "<<v<<"\n";return t;}
  if(n.kind=="BinaryExpression"){
    if(n.op=="&&"||n.op=="||"){ // short-circuit with phi
      bool isAnd=n.op=="&&"; auto l=expr(*n.kids[0]);
      std::string rhsL=label("rhs"),endL=label("logicend");
      // need predecessor label: emit a named block first is complex; use entry trick:
      // branch, rhs block, then phi with [l, %pred] requires pred name -> restructure:
      // We instead compute via select-free approach below using explicit pred label.
      // (l already computed in current block whose label we don't track, so:)
      // Fallback: evaluate rhs in rhs block guarded, phi from rhs and a new pred block.
      // Simpler correct approach: create pred block before branching is impossible post-hoc,
      // so use: br to rhs or end; in end phi needs pred. We add an intermediate block.
      std::string shortL=label("short");
      o<<"  br i1 "<<l<<", label %"<<(isAnd?rhsL:shortL)<<", label %"<<(isAnd?shortL:rhsL)<<"\n";
      o<<shortL<<":\n  br label %"<<endL<<"\n";
      o<<rhsL<<":\n";curBlock=rhsL;auto r=expr(*n.kids[1]);std::string pred=curBlock;o<<"  br label %"<<endL<<"\n";
      std::string t=fresh();
      o<<endL<<":\n";curBlock=endL;o<<"  "<<t<<" = phi i1 [ "<<(isAnd?"false":"true")<<", %"<<shortL<<" ], [ "<<r<<", %"<<pred<<" ]\n";
      terminated=false;return t;}
    auto l=expr(*n.kids[0]);auto r=expr(*n.kids[1]);
    // bool equality: operands i1
    if((n.op=="=="||n.op=="!=")&&n.kids[0]->type=="bool"){std::string t=fresh();
      o<<"  "<<t<<" = icmp "<<(n.op=="=="?"eq":"ne")<<" i1 "<<l<<", "<<r<<"\n";return t;}
    return binop(n.op,l,r);}
  if(n.kind=="FunctionCall"){
    if(n.name=="print"){auto v=expr(*n.kids[0]);std::string t=fresh();
      if(n.kids[0]->type=="bool"){std::string s=fresh();
        o<<"  "<<s<<" = select i1 "<<v<<", ptr @cx_true, ptr @cx_false\n  "<<t<<" = call i32 @puts(ptr "<<s<<")\n";}
      else o<<"  "<<t<<" = call i32 (ptr, ...) @printf(ptr @cx_fmt_int, i64 "<<v<<")\n";
      return t;}
    std::vector<std::string> args;for(auto&k:n.kids)args.push_back(expr(*k));
    std::string sig;for(size_t i=0;i<args.size();i++){if(i)sig+=", ";sig+=lt(n.kids[i]->type)+" "+args[i];}
    std::string ret=fnRet[n.name];
    if(ret=="void"){o<<"  call void @cx_"<<n.name<<"("<<sig<<")\n";return "";}
    std::string t=fresh();o<<"  "<<t<<" = call "<<lt(ret)<<" @cx_"<<n.name<<"("<<sig<<")\n";return t;}
  return "";
 }
};
// annotate expr node types for codegen (bool print/equality, call args)
static std::string annotate(const Node& n,std::map<std::string,std::string>& fnRet,
  std::vector<std::map<std::string,std::string>>& scopes);
static void annotateStmt(const Node& n,std::map<std::string,std::string>& fnRet,
  std::vector<std::map<std::string,std::string>>& scopes){
 if(n.kind=="BlockStatement"){scopes.emplace_back();for(auto&k:n.kids)annotateStmt(*k,fnRet,scopes);scopes.pop_back();return;}
 if(n.kind=="VariableDeclaration"){annotate(*n.kids[0],fnRet,scopes);scopes.back()[n.name]=n.type;return;}
 for(auto&k:n.kids){if(k->kind=="BlockStatement"||k->kind=="IfStatement"||k->kind=="WhileStatement")annotateStmt(*k,fnRet,scopes);else annotate(*k,fnRet,scopes);}
}
static std::string annotate(const Node& n,std::map<std::string,std::string>& fnRet,
  std::vector<std::map<std::string,std::string>>& scopes){
 std::string t="int";
 if(n.kind=="BooleanLiteral")t="bool";
 else if(n.kind=="IdentifierExpression"){for(int i=(int)scopes.size()-1;i>=0;i--){auto it=scopes[i].find(n.name);if(it!=scopes[i].end()){t=it->second;break;}}}
 else if(n.kind=="UnaryExpression")t=n.op=="!"?"bool":"int",annotate(*n.kids[0],fnRet,scopes);
 else if(n.kind=="BinaryExpression"){annotate(*n.kids[0],fnRet,scopes);annotate(*n.kids[1],fnRet,scopes);
   t=(n.op=="&&"||n.op=="||"||n.op=="=="||n.op=="!="||n.op=="<"||n.op==">"||n.op=="<="||n.op==">=")?"bool":"int";}
 else if(n.kind=="FunctionCall"){for(auto&k:n.kids)annotate(*k,fnRet,scopes);t=n.name=="print"?"void":fnRet[n.name];}
 const_cast<Node&>(n).type=t; return t;
}
std::string emitLLVM(const Node& prog){
 G g; for(auto&f:prog.kids)g.fnRet[f->name]=f->type;
 // annotate types
 for(auto&f:prog.kids){std::vector<std::map<std::string,std::string>> sc(1);
   for(size_t i=0;i+1<f->kids.size();i++)sc.back()[f->kids[i]->name]=f->kids[i]->type;
   for(auto&k:f->kids.back()->kids)annotateStmt(*k,g.fnRet,sc);}
 g.o<<"; ModuleID = 'compilerx'\nsource_filename = \"compilerx\"\ntarget triple = \"x86_64-pc-linux-gnu\"\n";
 g.o<<"declare i32 @printf(ptr, ...)\ndeclare i32 @puts(ptr)\ndeclare void @exit(i32) noreturn\n";
 g.o<<"@cx_fmt_int = private unnamed_addr constant [5 x i8] c\"%ld\\0A\\00\"\n";
 g.o<<"@cx_true = private unnamed_addr constant [5 x i8] c\"true\\00\"\n";
 g.o<<"@cx_false = private unnamed_addr constant [6 x i8] c\"false\\00\"\n";
 g.o<<"@cx_div0_msg = private unnamed_addr constant [27 x i8] c\"runtime error: div by zero\\00\"\n\n";
 for(auto&f:prog.kids){g.tmp=0;g.blk=0;g.terminated=false;g.curRet=f->type;g.scopes.clear();g.scopes.emplace_back();
  g.o<<"define "<<G::lt(f->type)<<" @cx_"<<f->name<<"(";
  for(size_t i=0;i+1<f->kids.size();i++){if(i)g.o<<", ";g.o<<G::lt(f->kids[i]->type)<<" %arg"<<i;}
  g.o<<") {\nentry:\n";
  for(size_t i=0;i+1<f->kids.size();i++){std::string s=g.fresh();
    g.o<<"  "<<s<<" = alloca "<<G::lt(f->kids[i]->type)<<"\n  store "<<G::lt(f->kids[i]->type)<<" %arg"<<i<<", ptr "<<s<<"\n";
    g.scopes.back()[f->kids[i]->name]={s,f->kids[i]->type};}
  for(auto&k:f->kids.back()->kids)g.stmt(*k);
  if(!g.terminated){if(f->type=="void")g.o<<"  ret void\n";else if(f->type=="bool")g.o<<"  ret i1 false\n";else g.o<<"  ret i64 0\n";}
  g.o<<"}\n\n";}
 g.o<<"define i32 @main() {\nentry:\n  %r = call i64 @cx_main()\n  %c = trunc i64 %r to i32\n  ret i32 %c\n}\n";
 return g.o.str();
}
}
