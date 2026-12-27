
#pragma once
#include <string>
#include <vector>
#include <memory>
#include <stdexcept>
namespace cx {
struct Loc{int line=1,col=1;};
struct Token{std::string type,lexeme; Loc loc;};
struct Diag : std::runtime_error{ Loc loc; std::string file,lineText; Diag(std::string m,Loc l,std::string f,std::string lt):std::runtime_error(m),loc(l),file(f),lineText(lt){} };
std::vector<Token> lex(const std::string& src,const std::string& file);
struct Node{ std::string kind,name,op,type,value; Loc loc; std::vector<std::unique_ptr<Node>> kids; Node(std::string k,Loc l):kind(k),loc(l){} };
std::unique_ptr<Node> parse(const std::vector<Token>& toks,const std::string& src,const std::string& file);
std::string astJson(const Node& n,int ind=0);
void printTree(const Node& n,int d=0);
std::string readFile(const std::string& p);
}
namespace cx { void semanticCheck(const Node& prog,const std::string& src,const std::string& file); std::string emitLLVM(const Node& prog); }
