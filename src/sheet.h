#ifndef SHEET_H
#define SHEET_H
#include <stdbool.h>

#define SHEET_COLS 26
#define SHEET_ROWS 100

typedef enum { CELL_EMPTY, CELL_NUMBER , CELL_TEXT, CELL_FORMULA} CellType ;

typedef enum {
    CELL_OK , CELL_ERR_PARSE, CELL_ERR_DIVO,CELL_ERR_REF,CELL_ERR_CYCLE, CELL_ERR_VALUE
} CellError;

typedef struct {
    char *raw ;/* what the user types , eg = A1+A2 (Null if empty)*/

    CellType type;
    double value; /*Number or result of the formula*/
        CellError error; /*CELL_OK unless the formula failed*/
} Cell;

/*Am assuming this is making the grid section*/
typedef struct {
    Cell cells[SHEET_ROWS][SHEET_COLS];
} Sheet;

void sheet_init(Sheet *s);
void sheet_free(Sheet *s);
void sheet_set(Sheet *s , int row , int col , const char *raw);