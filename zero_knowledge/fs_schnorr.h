#ifndef FS_SCHNORR_H
#define FS_SCHNORR_H

long long sha256(long long bit_commit_d[], long long proof[][2][3]);

void fs_schnorr_proof(int d, long long bit_commit_r[], long long bit_commit_d[], long long proof[][2][3]);
int fs_verify_schnorr(long long bit_commit_d[], long long proof[][2][3]);

void ni_prove_greater(int x1, int x2, long long r1, long long r2, long long bit_commit_d[], long long proof[][2][3]);
int ni_verify_greater(long long commit_x1, long long commit_x2, long long bit_commit_d[], long long proof[][2][3]);

#endif
