/*
 * trans.c - Matrix transpose B = A^T
 *
 * Each transpose function must have a prototype of the form:
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * A transpose function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

/*
 * transpose_submit - This is the solution transpose function that you
 *     will be graded on for Part B of the assignment. Do not change
 *     the description string "Transpose submission", as the driver
 *     searches for that string to identify the transpose function to
 *     be graded.
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, k;
    int a0, a1, a2, a3, a4, a5, a6, a7;
    int a8, a9, a10, a11;

    /*
     * 32 x 32: 8 x 8 blocking.  The eight values of one A row are loaded
     * before any B element is written, so the B writes cannot evict the
     * A line in the middle of the row.
     */
    if (M == 32 && N == 32) {
        for (i = 0; i < N; i += 8) {
            for (j = 0; j < M; j += 8) {
                for (k = i; k < i + 8; k++) {
                    a0 = A[k][j];
                    a1 = A[k][j + 1];
                    a2 = A[k][j + 2];
                    a3 = A[k][j + 3];
                    a4 = A[k][j + 4];
                    a5 = A[k][j + 5];
                    a6 = A[k][j + 6];
                    a7 = A[k][j + 7];

                    B[j][k] = a0;
                    B[j + 1][k] = a1;
                    B[j + 2][k] = a2;
                    B[j + 3][k] = a3;
                    B[j + 4][k] = a4;
                    B[j + 5][k] = a5;
                    B[j + 6][k] = a6;
                    B[j + 7][k] = a7;
                }
            }
        }
        return;
    }

    /*
     * 64 x 64: 8 x 8 blocks split into four 4 x 4 quadrants.  A whole
     * 8 x 8 block does not fit well in this 1 KB cache: all eight B rows
     * of one column block map to the same set.  The quadrant order below
     * keeps the A data in registers and uses B's top-right quadrant as a
     * temporary buffer for the bottom-left quadrant.
     */
    if (M == 64 && N == 64) {
        for (i = 0; i < N; i += 8) {
            for (j = 0; j < M; j += 8) {
                /* Top half of A: four rows, eight columns. */
                for (k = i; k < i + 4; k++) {
                    a0 = A[k][j];
                    a1 = A[k][j + 1];
                    a2 = A[k][j + 2];
                    a3 = A[k][j + 3];
                    a4 = A[k][j + 4];
                    a5 = A[k][j + 5];
                    a6 = A[k][j + 6];
                    a7 = A[k][j + 7];

                    B[j][k] = a0;
                    B[j + 1][k] = a1;
                    B[j + 2][k] = a2;
                    B[j + 3][k] = a3;

                    B[j][k + 4] = a4;
                    B[j + 1][k + 4] = a5;
                    B[j + 2][k + 4] = a6;
                    B[j + 3][k + 4] = a7;
                }

                /*
                 * Move the bottom-left A quadrant into B's top-right,
                 * while moving the old top-right B values into B's
                 * bottom-left.  The four B reads must happen before the
                 * four B writes.
                 */
                for (k = j; k < j + 4; k++) {
                    a0 = A[i + 4][k];
                    a1 = A[i + 5][k];
                    a2 = A[i + 6][k];
                    a3 = A[i + 7][k];

                    a4 = B[k][i + 4];
                    a5 = B[k][i + 5];
                    a6 = B[k][i + 6];
                    a7 = B[k][i + 7];

                    B[k][i + 4] = a0;
                    B[k][i + 5] = a1;
                    B[k][i + 6] = a2;
                    B[k][i + 7] = a3;

                    B[k + 4][i] = a4;
                    B[k + 4][i + 1] = a5;
                    B[k + 4][i + 2] = a6;
                    B[k + 4][i + 3] = a7;
                }

                /* Bottom-right A quadrant. */
                for (k = i + 4; k < i + 8; k++) {
                    a0 = A[k][j + 4];
                    a1 = A[k][j + 5];
                    a2 = A[k][j + 6];
                    a3 = A[k][j + 7];

                    B[j + 4][k] = a0;
                    B[j + 5][k] = a1;
                    B[j + 6][k] = a2;
                    B[j + 7][k] = a3;
                }
            }
        }
        return;
    }

    /*
     * 61 x 67 and the general case: 12 x 12 blocking.  The twelve A
     * values of a row are loaded into a0..a11 before the B writes, so
     * the full 12 x 12 block uses exactly 12 int local slots.  The last
     * partial column is handled one element at a time.
     */
    for (i = 0; i < N; i += 12) {
        for (j = 0; j < M; j += 12) {
            for (k = i; k < i + 12 && k < N; k++) {
                if (j + 12 <= M) {
                    a0 = A[k][j];
                    a1 = A[k][j + 1];
                    a2 = A[k][j + 2];
                    a3 = A[k][j + 3];
                    a4 = A[k][j + 4];
                    a5 = A[k][j + 5];
                    a6 = A[k][j + 6];
                    a7 = A[k][j + 7];
                    a8 = A[k][j + 8];
                    a9 = A[k][j + 9];
                    a10 = A[k][j + 10];
                    a11 = A[k][j + 11];

                    B[j][k] = a0;
                    B[j + 1][k] = a1;
                    B[j + 2][k] = a2;
                    B[j + 3][k] = a3;
                    B[j + 4][k] = a4;
                    B[j + 5][k] = a5;
                    B[j + 6][k] = a6;
                    B[j + 7][k] = a7;
                    B[j + 8][k] = a8;
                    B[j + 9][k] = a9;
                    B[j + 10][k] = a10;
                    B[j + 11][k] = a11;
                } else {
                    for (int t = j; t < M; t++)
                        B[t][k] = A[k][t];
                }
            }
        }
    }
}

/*
 * You can define additional transpose functions below. We've defined
 * a simple one below to help you get started.
 */

/*
 * trans - A simple baseline transpose function, not optimized for the cache.
 */
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
            tmp = A[i][j];
            B[j][i] = tmp;
        }
    }

}

/*
 * registerFunctions - This function registers your transpose
 *     functions with the driver.  At runtime, the driver will
 *     evaluate each of the registered functions and summarize their
 *     performance. This is a handy way to experiment with different
 *     transpose strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerTransFunction(transpose_submit, transpose_submit_desc);

    /* Register any additional transpose functions */
    registerTransFunction(trans, trans_desc);

}

/*
 * is_transpose - This helper function checks if B is the transpose of
 *     A. You can check the correctness of your transpose by calling
 *     it before returning from the transpose function.
 */
int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    int i, j;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; ++j) {
            if (A[i][j] != B[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}