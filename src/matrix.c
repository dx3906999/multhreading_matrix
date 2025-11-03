#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "matrix.h"
#include "thread_pool.h"

Matrix* newRandomMatrix(int rows, int cols) {
    Matrix* mat = (Matrix*)malloc(sizeof(Matrix));
    mat->rows = rows;
    mat->cols = cols;
    mat->data = (double**)malloc(rows * sizeof(double*));
    for (int i = 0; i < rows; i++) {
        mat->data[i] = (double*)malloc(cols * sizeof(double));
        for (int j = 0; j < cols; j++) {
            mat->data[i][j] = (double)(rand() % 100) / 10.0; 
        }
    }
    return mat;
}

void freeMatrix(Matrix* mat) {
    for (int i = 0; i < mat->rows; i++) {
        free(mat->data[i]);
    }
    free(mat->data);
    free(mat);
}

void unitMultiply(void* arg) {
    typedef struct {
        const Matrix* A;
        const Matrix* B;
        Matrix* C;
        int row;
        int col;
    } TaskArg;

    TaskArg* taskArg = (TaskArg*)arg;
    const Matrix* A = taskArg->A;
    const Matrix* B = taskArg->B;
    Matrix* C = taskArg->C;
    int row = taskArg->row;
    int col = taskArg->col;

    for (int k = 0; k < A->cols; k++) {
        C->data[row][col] = A->data[row][k] * B->data[k][col];
    }

    free(taskArg);
}

Matrix* multiplyMatrices(const Matrix* A, const Matrix* B, ThreadPool* pool) {
    if (A->cols != B->rows) {
        fprintf(stderr, "Incompatible matrix dimensions for multiplication.\n");
        return NULL;
    }

    Matrix* C = (Matrix*)malloc(sizeof(Matrix));
    C->rows = A->rows;
    C->cols = B->cols;
    C->data = (double**)malloc(C->rows * sizeof(double*));
    for (int i = 0; i < C->rows; i++) {
        C->data[i] = (double*)calloc(C->cols, sizeof(double));
    }

    suspendThreadPool(pool);

    clock_t start = clock();

    for (int i = 0; i < A->rows; i++) {
        for (int j = 0; j < B->cols; j++) {
            // C->data[i][j] = unitMultiply(A, B, i, j);
            typedef struct {
                const Matrix* A;
                const Matrix* B;
                Matrix* C;
                int row;
                int col;
            } TaskArg;

            TaskArg* arg = (TaskArg*)malloc(sizeof(TaskArg));
            arg->A = A;
            arg->B = B;
            arg->C = C;
            arg->row = i;
            arg->col = j;

            // addTask(pool, (void (*)(void*))unitMultiply, arg);
            addTasknoMutex(pool, (void (*)(void*))unitMultiply, arg);
        }
    }
    clock_t mid = clock();
    double task_add_time = ((double)(mid - start)) / CLOCKS_PER_SEC;
    printf("Time taken to add tasks: %.9f seconds\n", task_add_time);

    start = clock();
    resumeThreadPool(pool);
    waitAllTasks(pool);
    clock_t end = clock();
    double cpu_time_used = ((double)(end - start)) / CLOCKS_PER_SEC;
    printf("Run time taken: %.9f seconds\n", cpu_time_used);

    return C;
}

void unitBatchMultiply(void* arg) {
    BatchMultiplyArg* batchArg = (BatchMultiplyArg*)arg;
    const Matrix* A = batchArg->A;
    const Matrix* B = batchArg->B;
    Matrix* C = batchArg->C;
    int start_row = batchArg->start_row;
    int end_row = batchArg->end_row;

    for (int i = start_row; i < end_row; i++) {
        for (int j = 0; j < B->cols; j++) {
            for (int k = 0; k < A->cols; k++) {
                C->data[i][j] += A->data[i][k] * B->data[k][j];
            }
        }
    }

    free(batchArg);
}

Matrix* batchMultiplyMatrices(const Matrix* A, const Matrix* B, ThreadPool* pool, int batch_size) {
    if (A->cols != B->rows) {
        fprintf(stderr, "Incompatible matrix dimensions for multiplication.\n");
        return NULL;
    }

    Matrix* C = (Matrix*)malloc(sizeof(Matrix));
    C->rows = A->rows;
    C->cols = B->cols;
    C->data = (double**)malloc(C->rows * sizeof(double*));
    for (int i = 0; i < C->rows; i++) {
        C->data[i] = (double*)calloc(C->cols, sizeof(double));
    }

    suspendThreadPool(pool);

    clock_t start = clock();

    for (int i = 0; i < A->rows; i += batch_size) {
        BatchMultiplyArg* arg = (BatchMultiplyArg*)malloc(sizeof(BatchMultiplyArg));
        arg->A = A;
        arg->B = B;
        arg->C = C;
        arg->start_row = i;
        arg->end_row = (i + batch_size < A->rows) ? i + batch_size : A->rows;

        addTasknoMutex(pool, (void (*)(void*))unitBatchMultiply, arg);
    }

    clock_t mid = clock();
    double task_add_time = ((double)(mid - start)) / CLOCKS_PER_SEC;
    printf("Time taken to add tasks: %.9f seconds\n", task_add_time);

    start = clock();
    resumeThreadPool(pool);
    waitAllTasks(pool);
    clock_t end = clock();
    double cpu_time_used = ((double)(end - start)) / CLOCKS_PER_SEC;
    printf("Run time taken: %.9f seconds\n", cpu_time_used);

    return C;
}

void unitPieceMultiply(void* arg) {
    PieceMultiplyArg* pieceArg = (PieceMultiplyArg*)arg;
    const Matrix* A = pieceArg->A;
    const Matrix* B = pieceArg->B;
    Matrix* C = pieceArg->C;
    int start_row = pieceArg->start_row;
    int end_row = pieceArg->end_row;
    int start_col = pieceArg->start_col;
    int end_col = pieceArg->end_col;

    for (int m = start_row * C->cols + start_col; m < end_row * C->cols + end_col; m++)
    {
        int i = m / C->cols;
        int j = m % C->cols;
        for (int k = 0; k < A->cols; k++) {
            C->data[i][j] += A->data[i][k] * B->data[k][j];
        }
    }

    free(pieceArg);
}


Matrix* pieceMultiplyMatrices(const Matrix* A, const Matrix* B, ThreadPool* pool) {
    if (A->cols != B->rows) {
        fprintf(stderr, "Incompatible matrix dimensions for multiplication.\n");
        return NULL;
    }

    Matrix* C = (Matrix*)malloc(sizeof(Matrix));
    C->rows = A->rows;
    C->cols = B->cols;
    C->data = (double**)malloc(C->rows * sizeof(double*));
    for (int i = 0; i < C->rows; i++) {
        C->data[i] = (double*)calloc(C->cols, sizeof(double));
    }

    suspendThreadPool(pool);

    // clock_t start = clock();
    struct timespec start, mid, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    int total_elements = C->rows * C->cols;
    int piece_size = total_elements / pool->thread_num; 

    for (int m = 0; m < total_elements; m += piece_size) {
        PieceMultiplyArg* arg = (PieceMultiplyArg*)malloc(sizeof(PieceMultiplyArg));
        arg->A = A;
        arg->B = B;
        arg->C = C;
        arg->start_row = m / C->cols;
        arg->start_col = m % C->cols;
        int end_m = (m + piece_size < total_elements) ? m + piece_size : total_elements;
        arg->end_row = end_m / C->cols;
        arg->end_col = end_m % C->cols;
        if (arg->end_col == 0 && arg->end_row > arg->start_row) {
            arg->end_row--;
            arg->end_col = C->cols;
        }

        addTasknoMutex(pool, (void (*)(void*))unitPieceMultiply, arg);
    }

    // clock_t mid = clock();
    clock_gettime(CLOCK_MONOTONIC, &mid);
    double task_add_time = ((double)(mid.tv_sec - start.tv_sec) + (double)(mid.tv_nsec - start.tv_nsec) / 1e9);
    printf("Time taken to add tasks: %.9f seconds\n", task_add_time);

    start = mid;
    resumeThreadPool(pool);
    waitAllTasks(pool);
    clock_gettime(CLOCK_MONOTONIC, &end);
    double cpu_time_used = ((double)(end.tv_sec - start.tv_sec) + (double)(end.tv_nsec - start.tv_nsec) / 1e9);
    printf("Run time taken: %.9f seconds\n", cpu_time_used);

    return C;
}

void printMatrix(const Matrix* mat) {
    for (int i = 0; i < mat->rows; i++) {
        for (int j = 0; j < mat->cols; j++) {
            printf("%6.2f ", mat->data[i][j]);
        }
        printf("\n");
    }
}
