/****************************************************/
/* File: analyze.c                                  */
/* Semantic analyzer implementation                 */
/* for the TINY compiler                            */
/* Compiler Construction: Principles and Practice   */
/* Kenneth C. Louden                                */
/****************************************************/

#include "globals.h"
#include "symtab.h"
#include "analyze.h"
#include "util.h"

/* counter for variable memory locations */
static int location = 0;

/* 현재 분석 중인 함수의 Compound Statement */
static TreeNode *functionBody = NULL;

/* 중첩 블록의 이름을 구분하기 위한 번호 */
static int blockCount = 0;

/* Procedure traverse is a generic recursive 
 * syntax tree traversal routine:
 * it applies preProc in preorder and postProc 
 * in postorder to tree pointed to by t
 */
static void traverse( TreeNode * t,
               void (* preProc) (TreeNode *),
               void (* postProc) (TreeNode *) )
{ if (t != NULL)
  { preProc(t);
    { int i;
      for (i=0; i < MAXCHILDREN; i++)
        traverse(t->child[i],preProc,postProc);
    }
    postProc(t);
    traverse(t->sibling,preProc,postProc);
  }
}

/* nullProc is a do-nothing procedure to 
 * generate preorder-only or postorder-only
 * traversals from traverse
 */
static void nullProc(TreeNode * t)
{ if (t==NULL) return;
  else return;
}

static void declareSymbol(TreeNode *t)
{
    /* 내장 함수 이름의 재선언 방지 */
    if (t->lineno != 0 &&
        (strcmp(t->attr.name, "input") == 0 ||
         strcmp(t->attr.name, "output") == 0))
    {
        fprintf(listing,
                "Error: redeclaration of \"%s\" at line %d\n",
                t->attr.name, t->lineno);

        Error = TRUE;
        return;
    }

    /* 같은 Scope의 중복 선언 검사 */
    if (st_lookup_current(t->attr.name) != NULL)
    {
        fprintf(listing,
                "Error: redeclaration of \"%s\" at line %d\n",
                t->attr.name, t->lineno);

        Error = TRUE;
        return;
    }

    /* 현재 Scope에 식별자 등록 */
    t->symbol = st_insert(t->attr.name,
                          t->lineno,
                          location++,
                          t->kind.decl,
                          t->type,
                          t);
}

static void insertBuiltins(void)
{
    /* int input(void) */
    TreeNode *input = newDeclNode(FunK);

    input->attr.name = "input";
    input->type = Integer;
    input->lineno = 0;

    TreeNode *inputParam = newDeclNode(VoidParamK);

    inputParam->type = Void;
    inputParam->lineno = 0;

    input->child[0] = inputParam;

    /* Global Symbol Table에 input 등록 */
    declareSymbol(input);

    Scope inputScope = sc_create("input");
    sc_enter(inputScope);

    input->scope = inputScope;
    inputParam->scope = inputScope;

    sc_exit();


    /* void output(int value) */
    TreeNode *output = newDeclNode(FunK);

    output->attr.name = "output";
    output->type = Void;
    output->lineno = 0;

    TreeNode *outputParam = newDeclNode(ParamK);

    outputParam->attr.name = "value";
    outputParam->type = Integer;
    outputParam->lineno = 0;

    output->child[0] = outputParam;

    /* Global Symbol Table에 output 등록 */
    declareSymbol(output);

    Scope outputScope = sc_create("output");
    sc_enter(outputScope);

    output->scope = outputScope;
    outputParam->scope = outputScope;

    /* output의 매개변수 등록 */
    declareSymbol(outputParam);

    sc_exit();
}

static void useSymbol(TreeNode *t)
{
    /* 현재 Scope부터 상위 Scope까지 검색 */
    BucketList entry = st_lookup(t->attr.name);

    if (entry == NULL)
    {
        DeclKind kind;

        /* 선언되지 않은 함수 */
        if (t->kind.exp == CallK)
        {
            fprintf(listing,
                    "Error: undeclared function \"%s\" is called at line %d\n",
                    t->attr.name, t->lineno);

            kind = FunK;
        }

        /* 선언되지 않은 변수 */
        else
        {
            fprintf(listing,
                    "Error: undeclared variable \"%s\" is used at line %d\n",
                    t->attr.name, t->lineno);

            kind = VarK;
        }

        Error = TRUE;

        /* 암묵적 선언 생성 */
        entry = st_insert(t->attr.name,
                          t->lineno,
                          location++,
                          kind,
                          Undetermined,
                          NULL);
    }
    else
    {
        /* 기존 식별자의 등장 위치 추가 */
        st_add_lineno(entry, t->lineno);
    }

    /* 검색 결과 저장 */
    t->symbol = entry;
}

/* Procedure insertNode inserts 
 * identifiers stored in t into 
 * the symbol table 
 */
static void scopePreProc(TreeNode *t)
{
    switch (t->nodekind)
    {
      case DeclK:
        switch (t->kind.decl)
        {
            case VarK:
            case ParamK:
                declareSymbol(t);
                break;

            case FunK:
            {
                /* 함수 이름을 상위 Scope에 등록 */
                declareSymbol(t);

                /* 함수 본문의 주소 기억 */
                functionBody = t->child[1];

                /* 함수 Scope 생성 및 진입 */
                Scope scope = sc_create(t->attr.name);
                sc_enter(scope);

                break;
            }

            case VoidParamK:
                break;

            default:
                break;
        }
        break;

        case StmtK:
            if (t->kind.stmt == CompK)
            {
                /* 함수 본문이 아닌 경우에만 Scope 생성 */
                if (t != functionBody)
                {
                    char *name = malloc(32);

                    if (name == NULL)
                    {
                        fprintf(listing, "Out of memory error\n");
                        exit(1);
                    }

                    snprintf(name, 32, "block%d", ++blockCount);

                    Scope scope = sc_create(name);
                    sc_enter(scope);
                }
            }
            break;

        case ExpK:
          switch (t->kind.exp)
          {
              case IdK:
              case CallK:
                  useSymbol(t);
                  break;

              default:
                  break;
          }
          break;

        default:
            break;
    }

    /* 현재 Node가 속한 Scope 기록 */
    t->scope = sc_current();
}

static void scopePostProc(TreeNode *t)
{
    switch (t->nodekind)
    {
        case DeclK:
            if (t->kind.decl == FunK)
            {
                /* 함수 Scope 탈출 */
                sc_exit();

                functionBody = NULL;
            }
            break;

        case StmtK:
            if (t->kind.stmt == CompK)
            {
                /* 중첩 블록인 경우에만 Scope 탈출 */
                if (t != functionBody)
                {
                    sc_exit();
                }
            }
            break;

        default:
            break;
    }
}

/* Function buildSymtab constructs the symbol 
 * table by preorder traversal of the syntax tree
 */
void buildSymtab(TreeNode *syntaxTree)
{
    location = 0;
    functionBody = NULL;
    blockCount = 0;

    /* Global Scope 생성 및 진입 */
    Scope global = sc_create("global");
    sc_enter(global);

    /* 내장 함수 등록 */
    insertBuiltins();

    /* AST 순회 */
    traverse(syntaxTree, scopePreProc, scopePostProc);

    /* Global Scope 탈출 */
    sc_exit();

    if (TraceAnalyze)
    {
        fprintf(listing, "\nSymbol table:\n\n");
        printSymTab(listing);
    }
}

static void typeError(TreeNode * t, char * message)
{ fprintf(listing,"Type error at line %d: %s\n",t->lineno,message);
  Error = TRUE;
}

/* Procedure checkNode performs
 * type checking at a single tree node
 */
static void checkNode(TreeNode * t)
{ switch (t->nodekind)
  { case ExpK:
      switch (t->kind.exp)
      { case OpK:
          if ((t->child[0]->type != Integer) ||
              (t->child[1]->type != Integer))
            typeError(t,"Op applied to non-integer");
          if ((t->attr.op == EQ) || (t->attr.op == LT))
            t->type = Boolean;
          else
            t->type = Integer;
          break;
        case ConstK:
        case IdK:
          t->type = Integer;
          break;
        default:
          break;
      }
      break;
    case StmtK:
      switch (t->kind.stmt)
      { case IfK:
          if (t->child[0]->type == Integer)
            typeError(t->child[0],"if test is not Boolean");
          break;
        case AssignK:
          if (t->child[0]->type != Integer)
            typeError(t->child[0],"assignment of non-integer value");
          break;
        case WriteK:
          if (t->child[0]->type != Integer)
            typeError(t->child[0],"write of non-integer value");
          break;
        case RepeatK:
          if (t->child[1]->type == Integer)
            typeError(t->child[1],"repeat test is not Boolean");
          break;
        default:
          break;
      }
      break;
    default:
      break;

  }
}

/* Procedure typeCheck performs type checking 
 * by a postorder syntax tree traversal
 */
void typeCheck(TreeNode * syntaxTree)
{ traverse(syntaxTree,nullProc,checkNode);
}
