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
static BucketList hashTable[SIZE];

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
void st_insert( char * name, int lineno, int loc )
{ int h = hash(name);
  BucketList l =  hashTable[h];
  while ((l != NULL) && (strcmp(name,l->name) != 0))
    l = l->next;
  if (l == NULL) /* variable not yet in table */
  { l = (BucketList) malloc(sizeof(struct BucketListRec));
    l->name = name;
    l->lines = (LineList) malloc(sizeof(struct LineListRec));
    l->lines->lineno = lineno;
    l->memloc = loc;
    l->lines->next = NULL;
    l->next = hashTable[h];
    hashTable[h] = l; }
  else /* found in table, so just add line number */
  { LineList t = l->lines;
    while (t->next != NULL) t = t->next;
    t->next = (LineList) malloc(sizeof(struct LineListRec));
    t->next->lineno = lineno;
    t->next->next = NULL;
  }
} /* st_insert */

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
void printSymTab(FILE * listing)
{ int i;
  fprintf(listing,"Variable Name  Location   Line Numbers\n");
  fprintf(listing,"-------------  --------   ------------\n");
  for (i=0;i<SIZE;++i)
  { if (hashTable[i] != NULL)
    { BucketList l = hashTable[i];
      while (l != NULL)
      { LineList t = l->lines;
        fprintf(listing,"%-14s ",l->name);
        fprintf(listing,"%-8d  ",l->memloc);
        while (t != NULL)
        { fprintf(listing,"%4d ",t->lineno);
          t = t->next;
        }
        fprintf(listing,"\n");
        l = l->next;
      }
    }
  }
} /* printSymTab */
