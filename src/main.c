#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include "matrix.h"
#include "thread_pool.h"

int main(int argc, char const *argv[])
{
    if (argc!=6)
    {
        printf("Usage: %s <rows_A> <cols_A> <rows_B> <cols_B> <num_threads>\n", argv[0]);
        return -1;
    }

    int rows_A = atoi(argv[1]);
    int cols_A = atoi(argv[2]);
    int rows_B = atoi(argv[3]);
    int cols_B = atoi(argv[4]);
    int num_threads = atoi(argv[5]);

    if (cols_A != rows_B)
    {
        printf("Incompatible matrix dimensions\n");
        return -1;
    }

    #ifdef _WIN32
    printf("Windows ");
    #else
    printf("Linux ");
    #endif
    printf("Matrix Multiplication with Thread Pool\n");
    
    Matrix* A = newRandomMatrix(rows_A, cols_A);
    Matrix* B = newRandomMatrix(rows_B, cols_B);
    ThreadPool pool;
    initThreadPool(&pool, num_threads);
    // printMatrix(A);
    // printMatrix(B);

    clock_t start = clock();
    // Matrix* C = batchMultiplyMatrices(A, B, &pool, 10); 
    Matrix* C = pieceMultiplyMatrices(A, B, &pool);
    clock_t end = clock();

    // printMatrix(C);
    double cpu_time_used = ((double) (end - start)) / CLOCKS_PER_SEC;
    printf("Time taken: %.9f seconds\n", cpu_time_used);

    freeMatrix(A);
    freeMatrix(B);
    freeMatrix(C);
    printf("Destroying thread pool...\n");
    destroyThreadPool(&pool);
    return 0;
}

