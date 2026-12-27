#include "compilerx.h"
#include <map>
#include <sstream>
namespace cx{
struct FnSig{std::string ret; std::vector<std::string> params;};
struct S{
 std::string src,file; std::map<std::string,FnSig> fns;
 std::vector<std::map<std::string,std::string>> scopes; std::string curRet;
 [[noreturn]] void fail(const Node& n,const std::string& m){std::stringstream ss(src);std::string ln;for(int j=0;j<n.loc.line&&std::getline(ss,ln);j++){}throw Diag(m,n.loc,file,ln);}
 std::string* lookup(const std::string& name){for(int i=(int)scopes.size()-1;i>=0;i--){auto it=scopes[i].find(name);if(it!=scopes[i].end())return &it->second;}return nullptr;}
 // returns true if block definitely returns
 bool block(const Node& n){scopes.emplace_back();bool ret=false;for(auto&k:n.kids)ret=stmt(*k)||ret;scopes.pop_back();return ret;}
 bool stmt(const Node& n){
  if(n.kind=="BlockStatement")return block(n);
  if(n.kind=="VariableDeclaration"){if(n.type=="void")fail(n,"variable cannot have void type");
    if(scopes.back().count(n.name))fail(n,"duplicate declaration of '"+n.name+"' in same scope");
    std::string t=expr(*n.kids[0]); if(t!=n.type)fail(n,"type mismatch: '"+n.name+"' declared "+n.type+" but initializer is "+t);
    scopes.back()[n.name]=n.type; return false;}
  if(n.kind=="AssignmentStatement"){auto* v=lookup(n.name); if(!v)fail(n,"assignment to undefined variable '"+n.name+"'");
    std::string t=expr(*n.kids[0]); if(t!=*v)fail(n,"type mismatch: cannot assign "+t+" to "+*v+" variable '"+n.name+"'"); return false;}
  if(n.kind=="IfStatement"){if(expr(*n.kids[0])!="bool")fail(n,"if condition must be bool");
    bool a=stmt(*n.kids[1]); bool b=n.kids.size()>2?stmt(*n.kids[2]):false; return n.kids.size()>2&&a&&b;}
  if(n.kind=="WhileStatement"){if(expr(*n.kids[0])!="bool")fail(n,"while condition must be bool"); stmt(*n.kids[1]); return false;}
  if(n.kind=="ReturnStatement"){if(curRet=="void"){if(!n.kids.empty())fail(n,"void function cannot return a value");}
    else{if(n.kids.empty())fail(n,"missing return value, expected "+curRet);
      std::string t=expr(*n.kids[0]); if(t!=curRet)fail(n,"return type mismatch: expected "+curRet+", got "+t);} return true;}
  if(n.kind=="ExpressionStatement"){expr(*n.kids[0]); return false;}
  fail(n,"unknown statement "+n.kind);
 }
 std::string expr(const Node& n){
  if(n.kind=="IntegerLiteral")return "int";
  if(n.kind=="BooleanLiteral")return "bool";
  if(n.kind=="IdentifierExpression"){auto* v=lookup(n.name); if(!v)fail(n,"undefined variable '"+n.name+"'"); return *v;}
  if(n.kind=="UnaryExpression"){std::string t=expr(*n.kids[0]);
    if(n.op=="!"){if(t!="bool")fail(n,"operator ! requires bool, got "+t);return "bool";}
    if(t!="int")fail(n,"unary - requires int, got "+t); return "int";}
  if(n.kind=="BinaryExpression"){std::string l=expr(*n.kids[0]),r=expr(*n.kids[1]);
    if(n.op=="&&"||n.op=="||"){if(l!="bool"||r!="bool")fail(n,"operator "+n.op+" requires bool operands");return "bool";}
    if(n.op=="=="||n.op=="!="){if(l!=r||l=="void")fail(n,"operator "+n.op+" requires matching operand types");return "bool";}
    if(l!="int"||r!="int")fail(n,"operator "+n.op+" requires int operands");
    return (n.op=="<"||n.op==">"||n.op=="<="||n.op==">=")?"bool":"int";}
  if(n.kind=="FunctionCall"){
    if(n.name=="print"){if(n.kids.size()!=1)fail(n,"print takes exactly 1 argument");
      std::string t=expr(*n.kids[0]); if(t!="int"&&t!="bool")fail(n,"print requires int or bool, got "+t); return "void";}
    auto it=fns.find(n.name); if(it==fns.end())fail(n,"call to undefined function '"+n.name+"'");
    if(n.kids.size()!=it->second.params.size())fail(n,"'"+n.name+"' expects "+std::to_string(it->second.params.size())+" arguments, got "+std::to_string(n.kids.size()));
    for(size_t i=0;i<n.kids.size();i++){std::string t=expr(*n.kids[i]); if(t!=it->second.params[i])fail(*n.kids[i],"argument "+std::to_string(i+1)+" of '"+n.name+"' expects "+it->second.params[i]+", got "+t);}
    return it->second.ret;}
  fail(n,"unknown expression "+n.kind);
 }
};
void semanticCheck(const Node& prog,const std::string& src,const std::string& file){
 S s; s.src=src; s.file=file;
 for(auto&f:prog.kids){if(f->name=="print")s.fail(*f,"'print' is a builtin and cannot be redefined");
  if(s.fns.count(f->name))s.fail(*f,"duplicate function '"+f->name+"'");
  FnSig sig; sig.ret=f->type;
  for(size_t i=0;i+1<f->kids.size();i++){if(f->kids[i]->type=="void")s.fail(*f->kids[i],"parameter cannot have void type");sig.params.push_back(f->kids[i]->type);}
  s.fns[f->name]=sig;}
 for(auto&f:prog.kids){s.curRet=f->type; s.scopes.clear(); s.scopes.emplace_back();
  for(size_t i=0;i+1<f->kids.size();i++){auto&p=f->kids[i];
   if(s.scopes.back().count(p->name))s.fail(*p,"duplicate parameter '"+p->name+"'");
   s.scopes.back()[p->name]=p->type;}
  // body block shares param scope: inline its statements
  bool ret=false; auto& body=*f->kids.back();
  for(auto&k:body.kids)ret=s.stmt(*k)||ret;
  if(f->type!="void"&&!ret)s.fail(*f,"function '"+f->name+"' may reach end without returning "+f->type);}
}
}
