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

/* 현재 Type Checking 중인 함수 */
static TreeNode *currentFunction = NULL;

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


/* Type Checking 오류 출력 */
static void typeError(TreeNode *t, const char *message)
{
    fprintf(listing, "Error: %s at line %d\n",
            message, t->lineno);

    Error = TRUE;
}

/* Declaration의 자료형 검사 */
static void checkDeclaration(TreeNode *t)
{
    switch (t->kind.decl)
    {
        case VarK:
        case ParamK:
            if (t->type == Void ||
                t->type == VoidArray)
            {
                fprintf(listing,
                        "Error: The void-type variable is declared at line %d (name : \"%s\")\n",
                        t->lineno, t->attr.name);

                Error = TRUE;
            }
            break;

        case FunK:
        case VoidParamK:
            break;

        default:
            break;
    }
}

/* 식별자 및 배열 인덱싱 검사 */
static void checkIdentifier(TreeNode *t)
{
    ExpType declaredType = Undetermined;

    if (t->symbol != NULL &&
        t->symbol->kind != FunK)
    {
        declaredType = t->symbol->type;
    }

    /* 배열 인덱싱이 없는 경우 */
    if (t->child[0] == NULL)
    {
        t->type = declaredType;
        return;
    }

    /* 배열 인덱싱이 있는 경우 */
    int valid = TRUE;

    /* 인덱스의 자료형 검사 */
    if (t->child[0]->type != Integer)
    {
        fprintf(listing,
                "Error: Invalid array indexing at line %d (name : \"%s\"). Indices should be integer\n",
                t->lineno, t->attr.name);

        Error = TRUE;
        valid = FALSE;
    }

    /* 식별자가 정수 배열인지 검사 */
    if (declaredType != IntegerArray)
    {
        fprintf(listing,
                "Error: Invalid array indexing at line %d (name : \"%s\"). Indexing can only be allowed for int[] variables\n",
                t->lineno, t->attr.name);

        Error = TRUE;
        valid = FALSE;
    }

    /* 최종 자료형 결정 */
    if (valid)
    {
        t->type = Integer;
    }
    else
    {
        t->type = Undetermined;
    }
}

/* 이항 연산 검사 */
static void checkOperation(TreeNode *t)
{
    TreeNode *left = t->child[0];
    TreeNode *right = t->child[1];

    if (left->type == Integer &&
        right->type == Integer)
    {
        t->type = Integer;
    }
    else
    {
        typeError(t, "Invalid operation");
        t->type = Undetermined;
    }
}

/* 대입 연산 검사 */
static void checkAssignment(TreeNode *t)
{
    TreeNode *left = t->child[0];
    TreeNode *right = t->child[1];

    if ((left->type == Integer &&
         right->type == Integer) ||
        (left->type == IntegerArray &&
         right->type == IntegerArray))
    {
        t->type = left->type;
    }
    else
    {
        typeError(t, "Invalid assignment");
        t->type = Undetermined;
    }
}

/* 함수 호출 검사 */
static void checkFunctionCall(TreeNode *t)
{
    BucketList entry = t->symbol;
    int valid = TRUE;

    /* 호출 대상이 실제로 선언된 함수인지 검사 */
    if (entry == NULL ||
        entry->kind != FunK ||
        entry->declaration == NULL)
    {
        valid = FALSE;
    }
    else
    {
        /* 함수의 매개변수 목록 */
        TreeNode *param = entry->declaration->child[0];

        /* 실제 전달된 인자 목록 */
        TreeNode *arg = t->child[0];

        /* void는 매개변수가 없다는 의미 */
        if (param != NULL &&
            param->kind.decl == VoidParamK)
        {
            param = NULL;
        }

        /* 매개변수와 인자의 자료형 비교 */
        while (param != NULL && arg != NULL)
        {
            if (param->type != arg->type ||
                (param->type != Integer &&
                 param->type != IntegerArray))
            {
                valid = FALSE;
            }

            param = param->sibling;
            arg = arg->sibling;
        }

        /* 매개변수와 인자의 개수 검사 */
        if (param != NULL || arg != NULL)
        {
            valid = FALSE;
        }
    }

    /* 최종 자료형 결정 */
    if (valid)
    {
        t->type = entry->type;
    }
    else
    {
        fprintf(listing,
                "Error: Invalid function call at line %d (name : \"%s\")\n",
                t->lineno, t->attr.name);

        Error = TRUE;
        t->type = Undetermined;
    }
}

/* Expression의 자료형 검사 및 추론 */
static void checkExpression(TreeNode *t)
{
    switch (t->kind.exp)
    {
        case ConstK:
            t->type = Integer;
            break;

        case IdK:
            checkIdentifier(t);
            break;

        case CallK:
            checkFunctionCall(t);
            break;

        case OpK:
            checkOperation(t);
            break;

        case AssignK:
            checkAssignment(t);
            break;

        default:
            break;
    }
}

/* 조건식의 자료형 검사 */
static void checkCondition(TreeNode *t)
{
    TreeNode *condition = t->child[0];

    if (condition->type != Integer)
    {
        typeError(t, "Invalid condition");
    }
}

/* 반환문의 자료형 검사 */
static void checkReturn(TreeNode *t)
{
    if (currentFunction == NULL)
    {
        typeError(t, "Invalid return");
        return;
    }

    ExpType returnType = currentFunction->type;

    switch (t->kind.stmt)
    {
        case ReturnK:
            if (returnType != Integer ||
                t->child[0]->type != Integer)
            {
                typeError(t, "Invalid return");
            }
            break;

        case VoidReturnK:
            if (returnType != Void)
            {
                typeError(t, "Invalid return");
            }
            break;

        default:
            break;
    }
}


/* Statement의 자료형 검사 */
static void checkStatement(TreeNode *t)
{
    switch (t->kind.stmt)
    {
        case IfK:
        case IfElseK:
        case WhileK:
            checkCondition(t);
            break;

        case ReturnK:
        case VoidReturnK:
            checkReturn(t);
            break;

        case CompK:
            break;

        default:
            break;
    }
}

/* Type Checking 전처리 */
static void typePreProc(TreeNode *t)
{
    if (t->nodekind == DeclK &&
        t->kind.decl == FunK)
    {
        currentFunction = t;
    }
}

/* Type Checking 후처리 */
static void typePostProc(TreeNode *t)
{
    switch (t->nodekind)
    {
        case DeclK:
            checkDeclaration(t);

            if (t->kind.decl == FunK)
            {
                currentFunction = NULL;
            }
            break;

        case ExpK:
            checkExpression(t);
            break;

        case StmtK:
            checkStatement(t);
            break;

        default:
            break;
    }
}

/* Type Checking 시작 */
void typeCheck(TreeNode *syntaxTree)
{
    currentFunction = NULL;

    traverse(syntaxTree,
             typePreProc,
             typePostProc);
}
