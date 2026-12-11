/****************************************************/
/* File: symtab.c                                   */
/* Symbol table implementation for the TINY compiler*/
/* (allows only one symbol table)                   */
/* Symbol table is implemented as a chained         */
/* hash table                                       */
/* Compiler Construction: Principles and Practice   */
/* Kenneth C. Louden                                */
/****************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symtab.h"

/* SHIFT is the power of two used as multiplier
   in hash function  */
#define SHIFT 4

/* the hash function */
static int hash ( char * key )
{ int temp = 0;
  int i = 0;
  while (key[i] != '\0')
  { temp = ((temp << SHIFT) + key[i]) % SIZE;
    ++i;
  }
  return temp;
}


/* the hash table */
// 식별자를 저장하는 Hash table

static Scope globalScope = NULL;
static Scope currentScope = NULL;
static Scope scopeList = NULL;


Scope sc_create(char *name)
{
    // 새로운 Scope를 저장할 공간을 Heap에 할당
    Scope scope = (Scope)malloc(sizeof(struct ScopeRec));

    if (scope == NULL)
    {
        fprintf(listing, "Out of memory error\n");
        exit(1);
    }

    // 이름과 상위 Scope 설정
    scope->name = name;
    scope->parent = currentScope;

    // Scope의 깊이 설정
    if (currentScope == NULL)
    {
        scope->depth = 0;
        globalScope = scope;
    }
    else
    {
        scope->depth = currentScope->depth + 1;
    }

    // hash table 초기화
    // 새로운 scope를 만들었으므로 아직 선언된 식별자가 하나도 없음.
    for (int i = 0; i < SIZE; i++)
    {
        scope->hashTable[i] = NULL;
    }

    // 전체 scope 목록에 추가
    scope->next = scopeList;
    scopeList = scope;

    return scope;
}

void sc_enter(Scope scope)
{
    currentScope = scope;
}

void sc_exit(void)
{
    if (currentScope != NULL)
    {
        currentScope = currentScope->parent;
    }
}

Scope sc_current(void)
{
    return currentScope;
}

Scope sc_global(void)
{
    return globalScope;
}

/* Procedure st_insert inserts line numbers and
 * memory locations into the symbol table
 * loc = memory location is inserted only the
 * first time, otherwise ignored
 */
BucketList st_insert(char *name, int lineno, int loc,
                     DeclKind kind, ExpType type,
                     TreeNode *declaration)
{
    // scope가 없으면 식별자를 삽입할 공간도 없음. 현재 scope 확인.
    if (currentScope == NULL)
        return NULL;

    /* 동일 Scope의 중복 선언 방지 */
    if (st_lookup_current(name) != NULL)
        return NULL;

    int h = hash(name);

    /* 새로운 Symbol Table Entry 생성 */
    BucketList entry =
        (BucketList)malloc(sizeof(struct BucketListRec));

    if (entry == NULL)
    {
        fprintf(listing, "Out of memory error\n");
        exit(1);
    }

    /* 식별자 정보 저장 */
    entry->name = name;
    entry->memloc = loc;
    entry->kind = kind;
    entry->type = type;
    entry->declaration = declaration;

    /* 줄 번호 목록 초기화 */
    entry->lines = NULL;
    st_add_lineno(entry, lineno);

    /* 현재 Scope의 Hash Table에 삽입 */
    // entry가 hash table의 제일 앞으로 들어감.
    entry->next = currentScope->hashTable[h];
    currentScope->hashTable[h] = entry;

    return entry;
}

void st_add_lineno(BucketList entry, int lineno)
{
    if (entry == NULL)
        return;

    LineList line =
        (LineList)malloc(sizeof(struct LineListRec));

    if (line == NULL)
    {
        fprintf(listing, "Out of memory error\n");
        exit(1);
    }

    line->lineno = lineno;
    line->next = NULL;

    /* 첫 번째 등장 위치인 경우 */
    if (entry->lines == NULL)
    {
        entry->lines = line;
    }
    else
    {
        /* 기존 목록의 마지막에 추가 */
        LineList t = entry->lines;

        while (t->next != NULL)
        {
            t = t->next;
        }

        t->next = line;
    }
}

static BucketList st_lookup_in_scope(Scope scope, char *name)
{
    // 검색할 scope가 존재하는지 확인
    if (scope == NULL)
        return NULL;

    // 식별자의 hash값 계산
    int h = hash(name);

    BucketList l = scope->hashTable[h];

    // hash collision을 고려하여 맞는 값 찾을 때까지 검색
    while (l != NULL)
    {
        if (strcmp(name, l->name) == 0)
            return l;

        l = l->next;
    }

    return NULL;
}

BucketList st_lookup_current(char *name)
{
    return st_lookup_in_scope(currentScope, name);
}

BucketList st_lookup(char *name)
{
    /* Built-in functions */
    if (strcmp(name, "input") == 0 ||
        strcmp(name, "output") == 0)
    {
        BucketList entry =
            st_lookup_in_scope(globalScope, name);

        if (entry != NULL)
            return entry;
    }

    /* 일반적인 식별자 검색 */
    Scope scope = currentScope;

    while (scope != NULL)
    {
        BucketList entry =
            st_lookup_in_scope(scope, name);

        if (entry != NULL)
            return entry;

        scope = scope->parent;
    }

    return NULL;
}

/* Procedure printSymTab prints a formatted 
 * listing of the symbol table contents 
 * to the listing file
 */
void printSymTab(FILE *listing)
{
    Scope scope = scopeList;

    while (scope != NULL)
    {
        fprintf(listing, "\nScope: %s\n", scope->name);

        fprintf(listing,
                "Variable Name  Location   Line Numbers\n");
        fprintf(listing,
                "-------------  --------   ------------\n");

        for (int i = 0; i < SIZE; i++)
        {
            BucketList entry = scope->hashTable[i];

            while (entry != NULL)
            {
                fprintf(listing, "%-14s ", entry->name);
                fprintf(listing, "%-8d  ", entry->memloc);

                LineList line = entry->lines;

                while (line != NULL)
                {
                    fprintf(listing, "%4d ", line->lineno);
                    line = line->next;
                }

                fprintf(listing, "\n");

                entry = entry->next;
            }
        }

        scope = scope->next;
    }
}
