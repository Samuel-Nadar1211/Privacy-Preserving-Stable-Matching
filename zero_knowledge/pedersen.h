#ifndef PEDERSEN_H
#define PEDERSEN_H

extern const long long P;
extern const long long G;
extern const long long H;
extern const int K;

long long modexp(long long base, long long exp);
long long inverse(long long x);

long long commit(long long x, long long r);
void bit_commit(int d, long long r, long long bit_commit_r[], long long bit_commit_d[]);
int verify_bit_commit(long long commit_d, long long bit_commit_d[]);

#endif
