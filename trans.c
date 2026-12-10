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
    int row, col, i, j;
    int a, b, c, d, e, f, g, h;

    /* When four B rows span a multiple of the 1 KB cache, the two
     * halves of an 8x8 tile compete for the same four cache lines. */
    if (N % 64 == 0 && M % 8 == 0) {
        for (row = 0; row < N; row += 8) {
            for (col = 0; col < M; col += 8) {
                for (i = row; i < row + 4; ++i) {
                    a = A[i][col];
                    b = A[i][col + 1];
                    c = A[i][col + 2];
                    d = A[i][col + 3];
                    e = A[i][col + 4];
                    f = A[i][col + 5];
                    g = A[i][col + 6];
                    h = A[i][col + 7];
                    B[col][i] = a;
                    B[col + 1][i] = b;
                    B[col + 2][i] = c;
                    B[col + 3][i] = d;
                    /* Stage the upper-right quadrant beside these values. */
                    B[col][i + 4] = e;
                    B[col + 1][i + 4] = f;
                    B[col + 2][i + 4] = g;
                    B[col + 3][i + 4] = h;
                }
                for (j = col; j < col + 4; ++j) {
                    a = A[row + 4][j];
                    b = A[row + 5][j];
                    c = A[row + 6][j];
                    d = A[row + 7][j];
                    e = B[j][row + 4];
                    f = B[j][row + 5];
                    g = B[j][row + 6];
                    h = B[j][row + 7];
                    /* Finish this B line before writing its conflicting line. */
                    B[j][row + 4] = a;
                    B[j][row + 5] = b;
                    B[j][row + 6] = c;
                    B[j][row + 7] = d;
                    B[j + 4][row] = e;
                    B[j + 4][row + 1] = f;
                    B[j + 4][row + 2] = g;
                    B[j + 4][row + 3] = h;
                }
                for (i = row + 4; i < row + 8; ++i) {
                    a = A[i][col + 4];
                    b = A[i][col + 5];
                    c = A[i][col + 6];
                    d = A[i][col + 7];
                    B[col + 4][i] = a;
                    B[col + 5][i] = b;
                    B[col + 6][i] = c;
                    B[col + 7][i] = d;
                }
            }
        }
        return;
    }

    /* Load eight adjacent integers before issuing any conflicting B stores.
     * Sixteen source rows give each destination row two blocks per tile. */
    for (row = 0; row < N; row += 16) {
        for (col = 0; col + 8 <= M; col += 8) {
            for (i = row; i < row + 16 && i < N; ++i) {
                a = A[i][col];
                b = A[i][col + 1];
                c = A[i][col + 2];
                d = A[i][col + 3];
                e = A[i][col + 4];
                f = A[i][col + 5];
                g = A[i][col + 6];
                h = A[i][col + 7];
                B[col][i] = a;
                B[col + 1][i] = b;
                B[col + 2][i] = c;
                B[col + 3][i] = d;
                B[col + 4][i] = e;
                B[col + 5][i] = f;
                B[col + 6][i] = g;
                B[col + 7][i] = h;
            }
        }
        for (i = row; i < row + 16 && i < N; ++i)
            for (j = col; j < M; ++j)
                B[j][i] = A[i][j];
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
