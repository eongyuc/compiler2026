/****************************************************/
/* File: symtab.h                                   */
/* Symbol table interface for the TINY compiler     */
/* (allows only one symbol table)                   */
/* Compiler Construction: Principles and Practice   */
/* Kenneth C. Louden                                */
/****************************************************/

#ifndef _SYMTAB_H_
#define _SYMTAB_H_

#include "globals.h"

#define SIZE 211

/* Line number list */
typedef struct LineListRec
{
    int lineno;
    struct LineListRec *next;
} *LineList;


/* Symbol table entry */
typedef struct BucketListRec
{
    char *name;
    LineList lines;
    int memloc;

    DeclKind kind;
    ExpType type;
    TreeNode *declaration;

    struct BucketListRec *next;

} *BucketList;


/* Scope structure */
typedef struct ScopeRec
{
    char *name;
    int depth;

    struct ScopeRec *parent;

    BucketList hashTable[SIZE];

    struct ScopeRec *next;

} *Scope;

/* Scope management functions */
Scope sc_create(char *name);
void sc_enter(Scope scope);
void sc_exit(void);
Scope sc_current(void);
Scope sc_global(void);


/* Procedure st_insert inserts line numbers and
 * memory locations into the symbol table
 * loc = memory location is inserted only the
 * first time, otherwise ignored
 */
void st_insert( char * name, int lineno, int loc );

/* Function st_lookup returns the memory 
 * location of a variable or -1 if not found
 */
int st_lookup ( char * name );

/* Procedure printSymTab prints a formatted 
 * listing of the symbol table contents 
 * to the listing file
 */
void printSymTab(FILE * listing);

#endif
