#ifndef SCHNORR_H
#define SCHNORR_H

void schnorr_proof_A(int d, long long bit_commit_d[], long long proofA[][2], long long proofB[][2][2]);
void schnorr_proof_B(int d, long long bit_commit_r[], long long c, long long proofB[][2][2]);
int verify_schnorr(long long bit_commit_d[], long long c, long long proofA[][2], long long proofB[][2][2]);

void prove_greater_A(int x1, int x2, long long r1, long long r2, long long bit_commit_r[], long long bit_commit_d[], long long proofA[][2], long long proofB[][2][2]);
int verify_greater(long long commit_x1, long long commit_x2, long long bit_commit_d[], long long c, long long proofA[][2], long long proofB[][2][2]);

#endif
