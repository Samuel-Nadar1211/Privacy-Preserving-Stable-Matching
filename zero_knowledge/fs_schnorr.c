#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <openssl/evp.h>
#include <string.h>
#include "pedersen.h"
#include "fs_schnorr.h"

long long sha256(long long bit_commit_d[], long long proof[][2][3]) {
	EVP_MD_CTX *mdctx = EVP_MD_CTX_new();
    if (!mdctx) return -1;

    if (!EVP_DigestInit_ex(mdctx, EVP_sha256(), NULL)) {
        EVP_MD_CTX_free(mdctx);
        return -1;
    }

    for (int i = 0; i < K; i++) {
        long long elements[3] = { bit_commit_d[i], proof[i][0][0], proof[i][1][0] };
        EVP_DigestUpdate(mdctx, elements, sizeof(elements));
    }

    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int digest_len = 0;
    EVP_DigestFinal_ex(mdctx, digest, &digest_len);
    EVP_MD_CTX_free(mdctx);

    unsigned long long hash;
    memcpy(&hash, digest, sizeof(unsigned long long));
    
    return hash % (P - 1);
}

// long long sha256(long long bit_commit_d[], long long proof[][2][3]) {
//     long long hash = 0;
//     for (int i = 0; i < K; i++)
//         hash = bit_commit_d[i] ^ proof[i][0][0] ^ proof[i][1][0];
//     return hash % (P - 1);
// }

void fs_schnorr_proof(int d, long long bit_commit_r[], long long bit_commit_d[], long long proof[][2][3]) {    // proof - (u, c, z) for m=0, m=1
    srand(time(NULL));
    for (int i = 0; i < K; i++)
    {
        long long r = rand();
        if ((d >> i) & 1)   // d_i = 1
        {
            proof[i][0][1] = rand() % (P - 1);      // c_0
            proof[i][0][2] = rand() % (P - 1);      // z_0
            proof[i][0][0] = (modexp(H, proof[i][0][2]) * modexp(bit_commit_d[i], -proof[i][0][1])) % P;
            proof[i][1][2] = rand() % (P - 1);      // z_1 = r + c_1 * r'_1
            proof[i][1][0] = modexp(H, proof[i][1][2]);
        }
        else
        {
            proof[i][1][1] = rand() % (P - 1);
            proof[i][1][2] = rand() % (P - 1);
            proof[i][1][0] = (modexp(H, proof[i][1][2]) * modexp(bit_commit_d[i] * inverse(G) % P, -proof[i][1][1])) % P;
            proof[i][0][2] = rand() % (P - 1);
            proof[i][0][0] = modexp(H, proof[i][0][2]);
        }
    }
    
    long long c = sha256(bit_commit_d, proof);        // Fiat-Shamir
    for (int i = 0; i < K; i++)
        if ((d >> i) & 1)
        {
            proof[i][1][1] = c - proof[i][0][1];
            proof[i][1][2] += proof[i][1][1] * bit_commit_r[i];
        }
        else
        {
            proof[i][0][1] = c - proof[i][1][1];
            proof[i][0][2] += proof[i][0][1] * bit_commit_r[i];
        }
}

int fs_verify_schnorr(long long bit_commit_d[], long long proof[][2][3]) {
    long long c = sha256(bit_commit_d, proof);
    for (int i = 0; i < K; i++)
    {
        if ((proof[i][1][1] + proof[i][0][1]) % (P-1) != c)
            return 0;
        if (modexp(H, proof[i][0][2]) != proof[i][0][0] * modexp(bit_commit_d[i], proof[i][0][1]) % P)
            return 0;
        if (modexp(H, proof[i][1][2]) != proof[i][1][0] * modexp(bit_commit_d[i] * inverse(G) % P, proof[i][1][1]) % P)
            return 0;
    }
    return 1;
}

void ni_prove_greater(int x1, int x2, long long r1, long long r2, long long bit_commit_d[], long long proof[][2][3]) {   // x1 >= x2
    int d = x1 - x2;
    long long bit_commit_r[K];
    bit_commit(d, r1 - r2, bit_commit_r, bit_commit_d);
    fs_schnorr_proof(d, bit_commit_r, bit_commit_d, proof);
}

int ni_verify_greater(long long commit_x1, long long commit_x2, long long bit_commit_d[], long long proof[][2][3]) {
    long long commit_d = commit_x1 * inverse(commit_x2) % P;
    if (!verify_bit_commit(commit_d, bit_commit_d))
        return 0;
    return fs_verify_schnorr(bit_commit_d, proof);
}
