/* Bison grammar sketch — bison not installed in this VM; recursive-descent parser.cpp implements this grammar with same precedence. */
%token IDENT INT FN LET IF ELSE WHILE RETURN TRUE FALSE TYPEINT TYPEBOOL TYPEVOID ARROW EQ NE LE GE AND OR
%left OR
%left AND
%left EQ NE
%left '<' '>' LE GE
%left '+' '-'
%left '*' '/' '%'
%right '!'
%%
program: functions;
functions: %empty | functions function;
function: FN IDENT '(' params ')' ARROW type block;
%%
