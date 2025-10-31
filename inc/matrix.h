#ifndef MATRIX_H
#define MATRIX_H

#include "thread_pool.h"

typedef struct matrix
{
    int rows;
    int cols;
    double** data;  
}Matrix;

typedef struct BatchMultiplyArg {
    const Matrix* A;
    const Matrix* B;
    Matrix* C;
    int start_row;
    int end_row;
} BatchMultiplyArg;

typedef struct PieceMultiplyArg {
    const Matrix* A;
    const Matrix* B;
    Matrix* C;
    int start_row;
    int end_row;
    int start_col;
    int end_col;
} PieceMultiplyArg;

Matrix* newRandomMatrix(int rows, int cols);
void freeMatrix(Matrix* mat);
Matrix* multiplyMatrices(const Matrix* A, const Matrix* B, ThreadPool* pool);
Matrix* batchMultiplyMatrices(const Matrix* A, const Matrix* B, ThreadPool* pool, int batch_size);
Matrix* pieceMultiplyMatrices(const Matrix* A, const Matrix* B, ThreadPool* pool);
void printMatrix(const Matrix* mat);

#endif