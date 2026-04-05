#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <obliv.h>
#include "garble.h"

#define PORT "8080"
#define EVIL 0

// For testing
void gale_shapely(protocolIO *io) {
    int n_s = io->num_students;
    int n_a = io->num_advisors;
    int capacity = (n_s - 1) / n_a + 1;
    
    int *a_matches = (int *) malloc(n_s * sizeof(int));
    int *next = (int *) calloc(n_s, sizeof(int));
    int *count = (int *) calloc(n_a, sizeof(int));

    io->matching = (int *) malloc(n_s * sizeof(int));
    for (int s  = 0; s < n_s; s++)
        io->matching[s] = -1;
    
    bool free_exists = true;
    while (free_exists) {
        free_exists = false;

        for (int s = 0; s < n_s; s++) {
            if (io->matching[s] != -1)
                continue;

            free_exists = true;
            if (next[s] >= n_a) continue;

            int a = io->student_prefs[s * n_a + next[s]];
            next[s]++;
            if (count[a] < capacity) {
                a_matches[a * capacity + count[a]] = s;
                count[a]++;
                io->matching[s] = a;
            }
            else {
                int worst_idx = 0;
                for (int i = 1; i < count[a]; i++) {
                    if (io->advisor_rank[a * n_s + a_matches[a * capacity + i]] > io->advisor_rank[a * n_s + a_matches[a * capacity + worst_idx]]) {
                        worst_idx = i;
                    }
                }
                int worst_student = a_matches[a * capacity + worst_idx];

                if (io->advisor_rank[a * n_s + s] < io->advisor_rank[a * n_s + worst_student]) {
                    a_matches[a * capacity + worst_idx] = s;
                    io->matching[worst_student] = -1;
                    io->matching[s] = a;
                }
            }
        }
    }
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
    
    gale_shapely(&io);
    
    if (EVIL)
        for (int s = n_s - 1; s >= 0; s -= 2) {    // Random Shuffle
            int j = rand() % (s + 1);
            int temp = io.matching[s];
            io.matching[s] = io.matching[j];
            io.matching[j] = temp;
        }

    if (party == 1) {
        if (protocolAcceptTcp2P(&pd, PORT) != 0) return 1;
    }
    else {
        if (protocolConnectTcp2P(&pd, "localhost", PORT) != 0) return 1;
    }

    setCurrentParty(&pd, party);

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    execYaoProtocol(&pd, verify_stability, &io);

    clock_gettime(CLOCK_MONOTONIC, &end);
    double time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    cleanupProtocol(&pd);
    free(io.student_prefs);
    free(io.advisor_prefs);
    free(io.student_rank);
    free(io.advisor_rank);
    free(io.matching);

    printf("Result: Matching is %s\n", io.is_stable ? "STABLE" : "UNSTABLE");
    printf("Time taken: %.6f seconds\n", time_taken);
    return 0;
}
