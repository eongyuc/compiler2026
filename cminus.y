/****************************************************/
/* File: tiny.y                                     */
/* The TINY Yacc/Bison specification file           */
/* Compiler Construction: Principles and Practice   */
/* Kenneth C. Louden                                */
/****************************************************/
/* savedName, savedLineNo 제거, yyerror() 함수 원형 추가 */
%{
  #define YYPARSER

  #include "globals.h"
  #include "util.h"
  #include "scan.h"
  #include "parse.h"

  #define YYSTYPE TreeNode *

  static TreeNode *savedTree;
  static int yylex(void);
  int yyerror(char *message);
%}

/* 위치 추적 */
%locations

/* cminus.l에 있는 token이름과 일치 시킴 */
/* Reserved words */
%token IF ELSE WHILE RETURN INT VOID

/* Identifier and number */
%token ID NUM

/* Relational and assignment operators */
%token ASSIGN EQ NE LT LE GT GE

/* Arithmetic operators */
%token PLUS MINUS TIMES OVER

/* Brackets */
%token LPAREN RPAREN
%token LBRACE RBRACE
%token LCURLY RCURLY

/* Separators */
%token SEMI COMMA

/* Lexical error */
%token ERROR

%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE

%% /* Grammar */

program
    : declaration_list
      {
          savedTree = $1;
          $$ = $1;
      }
    ;

declaration_list
    : declaration_list declaration
      {
          TreeNode *t = $1;

          if (t != NULL)
          {
              while (t->sibling != NULL)
                  t = t->sibling;

              t->sibling = $2;
              $$ = $1;
          }
          else
              $$ = $2;
      }
    | declaration
      {
          $$ = $1;
      }
    ;

declaration
    : var_declaration
      {
          $$ = $1;
      }
    | fun_declaration
      {
          $$ = $1;
      }
    ;

var_declaration
    : type_specifier identifier SEMI
      {
          $$ = $1;
          $$->attr.name = $2->attr.name;
          $$->lineno = $2->lineno;

          free($2);
      }
    | type_specifier identifier LBRACE number RBRACE SEMI
      {
          $$ = $1;
          $$->attr.name = $2->attr.name;
          $$->lineno = $2->lineno;

          if ($$->type == Integer)
              $$->type = IntegerArray;
          else
              $$->type = VoidArray;

          $$->child[0] = $4;

          free($2);
      }
    ;

fun_declaration
    : type_specifier identifier LPAREN params RPAREN compound_stmt
      {
          $$ = $1;

          $$->kind.decl = FunK;
          $$->attr.name = $2->attr.name;
          $$->lineno = $2->lineno;

          $$->child[0] = $4;
          $$->child[1] = $6;

          free($2);
      }
    ;

params
    : param_list
      {
          $$ = $1;
      }
    | VOID
      {
          $$ = newDeclNode(VoidParamK);
          $$->type = Void;
      }
    ;

param_list
    : param_list COMMA param
      {
          TreeNode *t = $1;

          if (t != NULL)
          {
              while (t->sibling != NULL)
                  t = t->sibling;

              t->sibling = $3;
              $$ = $1;
          }
          else
              $$ = $3;
      }
    | param
      {
          $$ = $1;
      }
    ;

param
    : type_specifier identifier
      {
          $$ = $1;
          $$->kind.decl = ParamK;
          $$->attr.name = $2->attr.name;
          $$->lineno = $2->lineno;

          free($2);
      }
    | type_specifier identifier LBRACE RBRACE
      {
          $$ = $1;
          $$->kind.decl = ParamK;
          $$->attr.name = $2->attr.name;
          $$->lineno = $2->lineno;

          if ($$->type == Integer)
              $$->type = IntegerArray;
          else
              $$->type = VoidArray;

          free($2);
      }
    ;

compound_stmt
    : LCURLY local_declarations statement_list RCURLY
      {
          $$ = newStmtNode(CompK);

          $$->lineno = @$.last_line; // 추가

          $$->child[0] = $2;
          $$->child[1] = $3;
      }
    ;

local_declarations
    : local_declarations var_declaration
      {
          TreeNode *t = $1;

          if (t != NULL)
          {
              while (t->sibling != NULL)
                  t = t->sibling;

              t->sibling = $2;
              $$ = $1;
          }
          else
              $$ = $2;
      }
    | /* empty */
      {
          $$ = NULL;
      }
    ;

statement_list
    : statement_list statement
      {
          TreeNode *t = $1;

          if (t != NULL)
          {
              while (t->sibling != NULL)
                  t = t->sibling;

              t->sibling = $2;
              $$ = $1;
          }
          else
              $$ = $2;
      }
    | /* empty */
      {
          $$ = NULL;
      }
    ;

statement
    : expression_stmt
      {
          $$ = $1;
      }
    | compound_stmt
      {
          $$ = $1;
      }
    | selection_stmt
      {
          $$ = $1;
      }
    | iteration_stmt
      {
          $$ = $1;
      }
    | return_stmt
      {
          $$ = $1;
      }
    ;

expression_stmt
    : expression SEMI
      {
          $$ = $1;
      }
    | SEMI /* 세미콜론만 존재하는 statement도 문법적으로 가능 */
      {
          $$ = NULL;
      }
    ;

selection_stmt
    : IF LPAREN expression RPAREN statement
      %prec LOWER_THAN_ELSE 
      /* 위 문장으로 else보다 낮은 우선순위에 있게 됨. */
      /* if가 나왔는데 lookahead가 ELSE인 경우 shift 함. reduce하면 else없는 if문이 묶여버림. */
      /* 결국 가까운 if에 else가 연결됨. */
      {
          $$ = newStmtNode(IfK);

          $$->lineno = @$.last_line; // 추가

          $$->child[0] = $3;
          $$->child[1] = $5;
      }
    | IF LPAREN expression RPAREN statement ELSE statement
      {
          $$ = newStmtNode(IfElseK);

          $$->lineno = @$.last_line; // 추가

          $$->child[0] = $3;
          $$->child[1] = $5;
          $$->child[2] = $7;
      }
    ;

iteration_stmt
    : WHILE LPAREN expression RPAREN statement
      {
          $$ = newStmtNode(WhileK);

          $$->lineno = @$.last_line; // 추가

          $$->child[0] = $3;
          $$->child[1] = $5;
      }
    ;

return_stmt
    : RETURN SEMI /* return값이 없어도 reduce */
      {
          $$ = newStmtNode(VoidReturnK);

          $$->lineno = @$.last_line; // 추가
      }
    | RETURN expression SEMI
      {
          $$ = newStmtNode(ReturnK);

          $$->lineno = @$.last_line; // 추가

          $$->child[0] = $2;
      }
    ;

expression
    : var ASSIGN expression
      {
          $$ = newExpNode(AssignK);

          $$->lineno = @$.first_line; // 추가

          $$->child[0] = $1;
          $$->child[1] = $3;
      }
    | simple_expression
      {
          $$ = $1;
      }
    ;

var
    : identifier
      {
          $$ = $1;
      }
    | identifier LBRACE expression RBRACE
      {
          $$ = $1;
          $$->child[0] = $3;
      }
    ;

relop
    : LE
      {
          $$ = newExpNode(OpK);
          $$->attr.op = LE;
      }
    | LT
      {
          $$ = newExpNode(OpK);
          $$->attr.op = LT;
      }
    | GT
      {
          $$ = newExpNode(OpK);
          $$->attr.op = GT;
      }
    | GE
      {
          $$ = newExpNode(OpK);
          $$->attr.op = GE;
      }
    | EQ
      {
          $$ = newExpNode(OpK);
          $$->attr.op = EQ;
      }
    | NE
      {
          $$ = newExpNode(OpK);
          $$->attr.op = NE;
      }
    ;

simple_expression
    : additive_expression relop additive_expression
      {
          $$ = $2;

          $$->lineno = @$.first_line; // 추가

          $$->child[0] = $1;
          $$->child[1] = $3;
      }
    | additive_expression
      {
          $$ = $1;
      }
    ;

addop
    : PLUS
      {
          $$ = newExpNode(OpK);
          $$->attr.op = PLUS;
      }
    | MINUS
      {
          $$ = newExpNode(OpK);
          $$->attr.op = MINUS;
      }
    ;

additive_expression
    : additive_expression addop term
      {
          $$ = $2;

          $$->lineno = @$.first_line; // 추가

          $$->child[0] = $1;
          $$->child[1] = $3;
      }
    | term
      {
          $$ = $1;
      }
    ;

mulop
    : TIMES
      {
          $$ = newExpNode(OpK);
          $$->attr.op = TIMES;
      }
    | OVER
      {
          $$ = newExpNode(OpK);
          $$->attr.op = OVER;
      }
    ;

term
    : term mulop factor
      {
          $$ = $2;

          $$->lineno = @$.first_line; // 추가

          $$->child[0] = $1;
          $$->child[1] = $3;
      }
    | factor
      {
          $$ = $1;
      }
    ;

factor
    : LPAREN expression RPAREN
      {
          $$ = $2;
      }
    | var
      {
          $$ = $1;
      }
    | call
      {
          $$ = $1;
      }
    | number
      {
          $$ = $1;
      }
    ;

call
    : identifier LPAREN args RPAREN
      {
          $$ = $1;

          $$->kind.exp = CallK;
          $$->child[0] = $3;
      }
    ;

args
    : arg_list
      {
          $$ = $1;
      }
    | /* empty */
      {
          $$ = NULL;
      }
    ;

arg_list
    : arg_list COMMA expression
      {
          TreeNode *t = $1;

          if (t != NULL)
          {
              while (t->sibling != NULL)
                  t = t->sibling;

              t->sibling = $3;
              $$ = $1;
          }
          else
              $$ = $3;
      }
    | expression
      {
          $$ = $1;
      }
    ;

identifier
    : ID
      {
          $$ = $1;
      }
    ;

number
  : NUM
    {
        $$ = $1;
    }
  ;

type_specifier
    : INT
      {
          $$ = newDeclNode(VarK);
          $$->type = Integer;
      }
    | VOID
      {
          $$ = newDeclNode(VarK);
          $$->type = Void;
      }
    ;
%%

int yyerror(char * message)
{ fprintf(listing,"Syntax error at line %d: %s\n",lineno,message);
  fprintf(listing,"Current token: ");
  printToken(yychar,tokenString);
  Error = TRUE;
  return 0;
}

/* yylex calls getToken to make Yacc/Bison output
 * compatible with ealier versions of the TINY scanner
 */
static int yylex(void)
{
    TokenType token = getToken();

    /* 추가 : 현재 Token의 위치 정보 */
    yylloc.first_line = lineno;
    yylloc.last_line = lineno;
    yylloc.first_column = 1;
    yylloc.last_column = 1;

    yylval = NULL;

    if (token == ID)
    {
        yylval = newExpNode(IdK);
        yylval->attr.name = copyString(tokenString);
    }
    else if (token == NUM)
    {
        yylval = newExpNode(ConstK);
        yylval->attr.val = atoi(tokenString);
        yylval->type = Integer;
    }

    return token;
}

TreeNode * parse(void)
{ yyparse();
  return savedTree;
}

