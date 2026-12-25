
#include "compilerx.h"
#include <fstream>
#include <sstream>
#include <iostream>
namespace cx{
std::string readFile(const std::string& p){std::ifstream f(p); if(!f) throw std::runtime_error("cannot open "+p); std::stringstream ss; ss<<f.rdbuf(); return ss.str();}
struct P{
 const std::vector<Token>& t; size_t i=0; std::string src,file;
 const Token& cur(){return t[i];} bool eat(const std::string& k){if(cur().type==k){i++;return true;}return false;}
 Token expect(const std::string& k){if(cur().type!=k) fail("expected '"+k+"' got '"+cur().lexeme+"'"); return t[i++];}
 [[noreturn]] void fail(const std::string& m){int l=cur().loc.line; std::stringstream ss(src); std::string ln; for(int j=0;j<l&&std::getline(ss,ln);j++){} throw Diag(m,cur().loc,file,ln);}
 std::unique_ptr<Node> mk(std::string k,Loc l){return std::make_unique<Node>(k,l);}
 std::unique_ptr<Node> program(){auto n=mk("Program",cur().loc); while(cur().type!="EOF") n->kids.push_back(func()); return n;}
 std::string type(){ if(eat("int"))return "int"; if(eat("bool"))return "bool"; if(eat("void"))return "void"; fail("expected type"); }
 std::unique_ptr<Node> func(){auto loc=cur().loc; expect("fn"); auto n=mk("FunctionDeclaration",loc); n->name=expect("IDENT").lexeme; expect("(");
  if(cur().type!=")"){do{auto p=mk("Parameter",cur().loc); p->name=expect("IDENT").lexeme; expect(":"); p->type=type(); n->kids.push_back(std::move(p));}while(eat(","));}
  expect(")"); expect("->"); n->type=type(); n->kids.push_back(block()); return n;}
 std::unique_ptr<Node> block(){auto n=mk("BlockStatement",cur().loc); expect("{"); while(cur().type!="}"){if(cur().type=="EOF")fail("unexpected end of input, expected '}'"); n->kids.push_back(stmt());} expect("}"); return n;}
 std::unique_ptr<Node> stmt(){
  if(cur().type=="{") return block();
  if(eat("let")){auto n=mk("VariableDeclaration",t[i-1].loc); n->name=expect("IDENT").lexeme; expect(":"); n->type=type(); expect("="); n->kids.push_back(expr()); expect(";"); return n;}
  if(eat("if")){auto n=mk("IfStatement",t[i-1].loc); n->kids.push_back(expr()); n->kids.push_back(block()); if(eat("else")) n->kids.push_back(cur().type=="if"?stmt():block()); return n;}
  if(eat("while")){auto n=mk("WhileStatement",t[i-1].loc); n->kids.push_back(expr()); n->kids.push_back(block()); return n;}
  if(eat("return")){auto n=mk("ReturnStatement",t[i-1].loc); if(cur().type!=";") n->kids.push_back(expr()); expect(";"); return n;}
  // assignment or expr statement
  if(cur().type=="IDENT"&&i+1<t.size()&&t[i+1].type=="="){auto n=mk("AssignmentStatement",cur().loc); n->name=expect("IDENT").lexeme; expect("="); n->kids.push_back(expr()); expect(";"); return n;}
  auto n=mk("ExpressionStatement",cur().loc); n->kids.push_back(expr()); expect(";"); return n;
 }
 std::unique_ptr<Node> expr(){return logicOr();}
 std::unique_ptr<Node> bin(std::unique_ptr<Node> l,std::string op,std::unique_ptr<Node> r,Loc loc){auto n=mk("BinaryExpression",loc);n->op=op;n->kids.push_back(std::move(l));n->kids.push_back(std::move(r));return n;}
 std::unique_ptr<Node> logicOr(){auto l=logicAnd(); while(cur().type=="||"){auto loc=cur().loc;i++;l=bin(std::move(l),"||",logicAnd(),loc);} return l;}
 std::unique_ptr<Node> logicAnd(){auto l=equality(); while(cur().type=="&&"){auto loc=cur().loc;i++;l=bin(std::move(l),"&&",equality(),loc);} return l;}
 std::unique_ptr<Node> equality(){auto l=cmp(); while(cur().type=="=="||cur().type=="!="){auto op=cur().type;auto loc=cur().loc;i++;l=bin(std::move(l),op,cmp(),loc);} return l;}
 std::unique_ptr<Node> cmp(){auto l=add(); while(cur().type=="<"||cur().type==">"||cur().type=="<="||cur().type==">="){auto op=cur().type;auto loc=cur().loc;i++;l=bin(std::move(l),op,add(),loc);} return l;}
 std::unique_ptr<Node> add(){auto l=mul(); while(cur().type=="+"||cur().type=="-"){auto op=cur().type;auto loc=cur().loc;i++;l=bin(std::move(l),op,mul(),loc);} return l;}
 std::unique_ptr<Node> mul(){auto l=unary(); while(cur().type=="*"||cur().type=="/"||cur().type=="%"){auto op=cur().type;auto loc=cur().loc;i++;l=bin(std::move(l),op,unary(),loc);} return l;}
 std::unique_ptr<Node> unary(){if(cur().type=="!"||cur().type=="-"){auto n=mk("UnaryExpression",cur().loc);n->op=cur().type;i++;n->kids.push_back(unary());return n;} return primary();}
 std::unique_ptr<Node> primary(){
  auto tok=cur();
  if(eat("INT")){auto n=mk("IntegerLiteral",tok.loc);n->value=tok.lexeme;n->type="int";return n;}
  if(cur().type=="true"||cur().type=="false"){i++;auto n=mk("BooleanLiteral",tok.loc);n->value=tok.lexeme;n->type="bool";return n;}
  if(eat("(")){auto e=expr();expect(")");return e;}
  if(cur().type=="IDENT"){i++; if(eat("(")){auto n=mk("FunctionCall",tok.loc);n->name=tok.lexeme; if(cur().type!=")"){do n->kids.push_back(expr());while(eat(","));} expect(")"); return n;} auto n=mk("IdentifierExpression",tok.loc);n->name=tok.lexeme;return n;}
  fail("expected expression");
 }
};
std::unique_ptr<Node> parse(const std::vector<Token>& t,const std::string& s,const std::string& f){P p{t,0,s,f}; auto n=p.program(); p.expect("EOF"); return n;}
static std::string esc(const std::string& s){std::string o;for(char c:s){if(c=='"')o+="\\\"";else if(c=='\\')o+="\\\\";else o+=c;}return o;}
std::string astJson(const Node& n,int ind){std::string p(ind,' '),o=p+"{\"kind\":\""+n.kind+"\",\"line\":"+std::to_string(n.loc.line)+",\"col\":"+std::to_string(n.loc.col);
 if(!n.name.empty())o+=",\"name\":\""+esc(n.name)+"\""; if(!n.op.empty())o+=",\"op\":\""+esc(n.op)+"\""; if(!n.type.empty())o+=",\"type\":\""+n.type+"\""; if(!n.value.empty())o+=",\"value\":\""+n.value+"\"";
 o+=",\"children\":["; for(size_t i=0;i<n.kids.size();i++){if(i)o+=",";o+="\n"+astJson(*n.kids[i],ind+2);} if(!n.kids.empty())o+="\n"+p; o+="]}"; return o;}
void printTree(const Node& n,int d){std::cout<<std::string(d*2,' ')<<n.kind; if(!n.name.empty())std::cout<<" "<<n.name; if(!n.op.empty())std::cout<<" "<<n.op; if(!n.type.empty())std::cout<<" : "<<n.type; if(!n.value.empty())std::cout<<" = "<<n.value; std::cout<<" ("<<n.loc.line<<":"<<n.loc.col<<")\n"; for(auto&k:n.kids)printTree(*k,d+1);}
}
