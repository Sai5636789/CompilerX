/* Flex spec for CX — flex not installed in this VM (checked 2026-12-25); hand-written lexer.cpp implements identical token rules. Regenerate when flex available. */
%option noyywrap
%%
fn|let|if|else|while|return|true|false|int|bool|void { /* keyword */ }
[a-zA-Z_][a-zA-Z0-9_]* { /* IDENT */ }
[0-9]+ { /* INT */ }
"->"|"=="|"!="|"<="|">="|"&&"|"||" { /* operator */ }
[+\-*/%<>=!(){};,:] { /* delimiter */ }
\/\/.* { /* comment */ }
[ \t\r\n]+ { }
. { /* diagnostic */ }
%%
