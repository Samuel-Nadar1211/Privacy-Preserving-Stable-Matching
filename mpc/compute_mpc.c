#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <obliv.h>
#include "garble.h"

#define PORT "8080"

int verify (protocolIO *io) {       // Verify Stability of Matching
    int n_s = io->num_students;
    int n_a = io->num_advisors;
    int capacity = (n_s - 1) / n_a + 1;
    for (int a = 0; a < n_a; a++) {
        int i = 0;
        for (int j = 0; j < n_s && i < capacity; j++) {
            int s = io->advisor_prefs[a * n_s + j];
            if (io->matching[s] == a)
                i++;
            else if (io->student_rank[s * n_a + io->matching[s]] > io->student_rank[s * n_a + a])
                return 0;
        }
    }
    return 1;
}

int main(int argc, char *argv[]) {
    if (argc != 4) { 
        printf("Usage: %s <party_id> <students> <advisors>\n", argv[0]);
        return 1; 
    }

    ProtocolDesc pd;
    protocolIO io;
    
    int party = atoi(argv[1]); // 1 for Server, 2 for io.advisor
    int n_s = atoi(argv[2]);
    int n_a = atoi(argv[3]);
    io.num_students = n_s;
    io.num_advisors = n_a;
    io.student_prefs = (int *) calloc (n_s * n_a, sizeof(int));
    io.advisor_prefs = (int *) calloc (n_a * n_s, sizeof(int));
    io.student_rank = (int *) calloc (n_s * n_a, sizeof(int));
    io.advisor_rank = (int *) calloc (n_a * n_s, sizeof(int));
    io.matching = (int *) calloc (n_s, sizeof(int));

    srand(32);
    for (int s = 0; s < n_s; s++) {
        for (int a = 0; a < n_a; a++)
            io.student_prefs[s * n_a + a] = a;
        for (int a = n_a - 1; a > 0; a--) {     // Random Shuffle
            int k = rand() % (a + 1);
            int temp = io.student_prefs[s * n_a + a];
            io.student_prefs[s * n_a + a] = io.student_prefs[s * n_a + k];
            io.student_prefs[s * n_a + k] = temp;
        }
    }

    for (int a = 0; a < n_a; a++) {
        for (int s = 0; s < n_s; s++)
            io.advisor_prefs[a * n_s + s] = s;
        for (int s = n_s - 1; s > 0; s--) {
            int k = rand() % (s + 1);
            int temp = io.advisor_prefs[a * n_s + s];
            io.advisor_prefs[a * n_s + s] = io.advisor_prefs[a * n_s + k];
            io.advisor_prefs[a * n_s + k] = temp;
        }
    }

    for (int s = 0; s < n_s; s++) 
        for (int a = 0; a < n_a; a++) 
            io.student_rank[s * n_a + io.student_prefs[s * n_a + a]] = a;

    for (int a = 0; a < n_a; a++) 
        for (int s = 0; s < n_s; s++) 
            io.advisor_rank[a * n_s + io.advisor_prefs[a * n_s + s]] = s;

    if (party == 1) {
        if (protocolAcceptTcp2P(&pd, PORT) != 0) return 1;
    }
    else {
        if (protocolConnectTcp2P(&pd, "localhost", PORT) != 0) return 1;
    }

    setCurrentParty(&pd, party);

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    execYaoProtocol(&pd, gale_shapley_obliv, &io);
    
    clock_gettime(CLOCK_MONOTONIC, &end);
    double time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    cleanupProtocol(&pd);
    int is_stable = verify(&io);

    free(io.student_prefs);
    free(io.advisor_prefs);
    free(io.student_rank);
    free(io.advisor_rank);
    free(io.matching);

    printf("Result: Matching is %s\n", is_stable ? "STABLE" : "UNSTABLE");
    printf("Time taken: %.6f seconds\n", time_taken);
    return 0;
}
