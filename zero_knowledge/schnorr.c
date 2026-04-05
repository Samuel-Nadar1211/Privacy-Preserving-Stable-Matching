#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "pedersen.h"
#include "schnorr.h"

void schnorr_proof_A(int d, long long bit_commit_d[], long long proofA[][2], long long proofB[][2][2]) {
    srand(time(NULL));
    for (int i = 0; i < K; i++)
    {
        long long r = rand();
        if ((d >> i) & 1)   // d_i = 1
        {
            proofB[i][0][0] = rand() % (P - 1);      // c_0
            proofB[i][0][1] = rand() % (P - 1);      // z_0
            proofA[i][0] = (modexp(H, proofB[i][0][1]) * modexp(bit_commit_d[i], -proofB[i][0][0])) % P;
            proofB[i][1][1] = rand() % (P - 1);
            proofA[i][1] = modexp(H, proofB[i][1][1]);
        }
        else
        {
            proofB[i][1][0] = rand() % (P - 1);
            proofB[i][1][1] = rand() % (P - 1);
            proofA[i][1] = (modexp(H, proofB[i][1][1]) * modexp(bit_commit_d[i] * inverse(G) % P, -proofB[i][1][0])) % P;
            proofB[i][0][1] = rand() % (P - 1);
            proofA[i][0] = modexp(H, proofB[i][0][1]);
        }
    }
}

void schnorr_proof_B(int d, long long bit_commit_r[], long long c, long long proofB[][2][2]) {
    for (int i = 0; i < K; i++)
        if ((d >> i) & 1)
        {
            proofB[i][1][0] = c - proofB[i][0][0];
            proofB[i][1][1] += proofB[i][1][0] * bit_commit_r[i];
        }
        else
        {
            proofB[i][0][0] = c - proofB[i][1][0];
            proofB[i][0][1] += proofB[i][0][0] * bit_commit_r[i];
        }
}

int verify_schnorr(long long bit_commit_d[], long long c, long long proofA[][2], long long proofB[][2][2]) {
    for (int i = 0; i < K; i++)
    {
        if ((proofB[i][1][0] + proofB[i][0][0]) % (P-1) != c)
            return 0;
        if (modexp(H, proofB[i][0][1]) != proofA[i][0] * modexp(bit_commit_d[i], proofB[i][0][0]) % P)
            return 0;
        if (modexp(H, proofB[i][1][1]) != proofA[i][1] * modexp(bit_commit_d[i] * inverse(G) % P, proofB[i][1][0]) % P)
            return 0;
    }
    return 1;
}

void prove_greater_A(int x1, int x2, long long r1, long long r2, long long bit_commit_r[], long long bit_commit_d[], long long proofA[][2], long long proofB[][2][2]) {   // x1 >= x2
    int d = x1 - x2;
    bit_commit(d, r1 - r2, bit_commit_r, bit_commit_d);
    schnorr_proof_A(d, bit_commit_d, proofA, proofB);
}

// void prove_greater_B(int x1, int x2, long long bit_commit_r[], long long c, long long proofB[][2][2]) {   // x1 >= x2
//     schnorr_proof_B(x1 - x2, bit_commit_r, c, proofB);
// }

int verify_greater(long long commit_x1, long long commit_x2, long long bit_commit_d[], long long c, long long proofA[][2], long long proofB[][2][2]) {
    long long commit_d = commit_x1 * inverse(commit_x2) % P;
    if (!verify_bit_commit(commit_d, bit_commit_d))
        return 0;
    return verify_schnorr(bit_commit_d, c, proofA, proofB);
}
