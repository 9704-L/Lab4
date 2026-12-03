/*
 * mul.c - Matrix multiply C = A * B
 *
 * Each multiply function must have a prototype of the form:
 * void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);
 *
 * A multiply function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);

/*
 * mul_submit - This is the solution multiply function that you will be
 *     graded on for Part C of the assignment. Do not change the
 *     description string "Multiply submission", as the driver searches
 *     for that string to identify the multiply function to be graded.
 *     C starts out holding garbage, so every element of C must be written.
 */
char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i0, j0, i, j, k;
    int av[8], bv[8];

    /*
     * 32 x 32: 8 x 8 rank-1 updates.
     *
     * Fix an 8 x 8 C block.  For each k, load the eight A column values
     * and the eight B row values, then add their outer product to C.
     * The C block is only 8 cache lines; A is 8 lines and B is 1 line,
     * so the whole working set fits in the 32-line cache and the C
     * block stays resident while all 64 products are accumulated.
     * av[] and bv[] use exactly 16 int local slots.
     */
    if (M == 32 && N == 32) {
        for (i0 = 0; i0 < 32; i0 += 8) {
            for (j0 = 0; j0 < 32; j0 += 8) {
                for (i = 0; i < 8; i++)
                    for (j = 0; j < 8; j++)
                        C[i0 + i][j0 + j] = 0;

                for (k = 0; k < 32; k++) {
                    for (i = 0; i < 8; i++)
                        av[i] = A[i0 + i][k];
                    for (j = 0; j < 8; j++)
                        bv[j] = B[k][j0 + j];

                    for (i = 0; i < 8; i++)
                        for (j = 0; j < 8; j++)
                            C[i0 + i][j0 + j] += av[i] * bv[j];
                }
            }
        }
        return;
    }

    /* Generic fallback for other dimensions. */
    for (i = 0; i < N; i++)
        for (j = 0; j < N; j++)
            C[i][j] = 0;

    for (i = 0; i < N; i++)
        for (j = 0; j < N; j++)
            for (k = 0; k < M; k++)
                C[i][j] += A[i][k] * B[k][j];
}

/*
 * mul - A simple baseline multiply function, not optimized for the cache.
 */
char mul_desc[] = "Simple i-j-k multiply";
void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            tmp = 0;
            for (k = 0; k < M; k++)
                tmp += A[i][k] * B[k][j];
            C[i][j] = tmp;
        }
    }
}

/*
 * registerFunctions - This function registers your multiply functions
 *     with the driver. At runtime, the driver will evaluate each of the
 *     registered functions and summarize their performance. This is a
 *     handy way to experiment with different multiply strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerMulFunction(mul_submit, mul_submit_desc);

    /* Register any additional multiply functions */
    registerMulFunction(mul, mul_desc);
}

/*
 * is_mul - This helper function checks if C is the product of A and B.
 *     You can check the correctness of your multiply by calling it
 *     before returning from the multiply function.
 */
int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, num;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            num = 0;
            for (k = 0; k < M; k++)
                num += A[i][k] * B[k][j];
            if (num != C[i][j])
                return 0;
        }
    }
    return 1;
}