#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "pedersen.h"

const long long P = 32749; // large prime (toy)
const long long G = 5;
const long long H = 7;
const int K = 12;

long long modexp(long long base, long long exp) {
    long long res = 1;
    base %= P;
    exp %= (P-1);
    if (exp < 0)
        exp += (P-1);

    while (exp > 0) {
        if (exp & 1) res = (res * base) % P;
        base = (base * base) % P;
        exp >>= 1;
    }
    return res;
}


long long inverse(long long x) {
    return modexp(x, P - 2);
}

long long commit(long long x, long long r) {
    return (modexp(G, x) * modexp(H, r)) % P;
}

void bit_commit(int d, long long r, long long bit_commit_r[], long long bit_commit_d[]) {
    srand(time(NULL));

    bit_commit_r[0] = r;
    for (int i = 1; i < K; i++)
    {
        int random = rand() % (P - 1);
        bit_commit_r[i] = random;
        bit_commit_d[i] = commit((d >> i) & 1, random);
        bit_commit_r[0] = (bit_commit_r[0] - (random << i) % (P - 1)) % (P - 1);
        if (bit_commit_r[0] < 0) bit_commit_r[0] += (P - 1);
    }
    bit_commit_d[0] = commit(d & 1, bit_commit_r[0]);
}

int verify_bit_commit(long long commit_d, long long bit_commit_d[]) {
    long long acc = 1;
    for (int i = 0; i < K; i++)
        acc = (acc * modexp(bit_commit_d[i], 1 << i)) % P;
    
    return (acc == commit_d);
}
