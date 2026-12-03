/****************************************************/
/* File: tiny.l                                     */
/* Lex specification for TINY                       */
/* Compiler Construction: Principles and Practice   */
/* Kenneth C. Louden                                */
/****************************************************/

%{
#include "globals.h"
#include "util.h"
#include "scan.h"
/* lexeme of identifier or reserved word */
char tokenString[MAXTOKENLEN+1];
%}

digit       [0-9]
number      {digit}+
letter      [a-zA-Z]
identifier  {letter}({letter}|{digit})*
newline     \n
whitespace  [ \t\r]+

%%

"if"            {return IF;}
"else"          {return ELSE;}
"while"         {return WHILE;}
"return"        {return RETURN;}
"int"           {return INT;}
"void"          {return VOID;}


"=="            {return EQ;}
"!="            {return NE;}
"<="            {return LE;}
">="            {return GE;}
"<"             {return LT;}
">"             {return GT;}
"="             {return ASSIGN;}

"+"             {return PLUS;}
"-"             {return MINUS;}
"*"             {return TIMES;}
"/"             {return OVER;}

"("             {return LPAREN;}
")"             {return RPAREN;}
"["             {return LBRACE;}
"]"             {return RBRACE;}
"{"             {return LCURLY;}
"}"             {return RCURLY;}

";"             {return SEMI;}
","             {return COMMA;}

{number}        {return NUM;}
{identifier}    {return ID;}
{newline}       {lineno++;}
{whitespace}    {/* skip whitespace */}

"/*"            {
                    int c;
                    int prev = 0;

                    while ((c = input()) != 0)
                    {
                        if (c == '\n')
                            lineno++;

                        if (prev == '*' && c == '/')
                            break;

                        prev = c;
                    }
                }

.               {return ERROR;}

%%


TokenType getToken(void)
{
    static int firstTime = TRUE;
    TokenType currentToken;

    if (firstTime)
    {
        firstTime = FALSE;
        lineno++;
        yyin = source;
        yyout = listing;
    }

    currentToken = yylex();

    if (currentToken == ENDFILE)
    {
        tokenString[0] = '\0';
    }
    else
    {
        strncpy(tokenString, yytext, MAXTOKENLEN);
        tokenString[MAXTOKENLEN] = '\0';
    }

    if (TraceScan)
    {
        fprintf(listing, "\t%d: ", lineno);
        printToken(currentToken, tokenString);
    }

    return currentToken;
}

