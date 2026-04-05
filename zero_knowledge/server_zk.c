#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include <time.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "pedersen.h"
#include "schnorr.h"

#define PORT 8080
#define EVIL 0

int NUM_STUDENTS;
int NUM_ADVISORS;
int MAX_CAPACITY;

typedef struct {
    int *preference;
    int next;           // next advisor to propose
    int matched_to;     // -1 if free
} Student;

typedef struct {
    int *preference;
    int *matches;
    int count;          // number of current matches
} Advisor;


void gale_shapley(Student student[], Advisor advisor[], int advisor_rank[][NUM_STUDENTS]) {
    bool free_exists = true;

    while (free_exists) {
        free_exists = false;

        for (int s = 0; s < NUM_STUDENTS; s++) {
            if (student[s].matched_to != -1)
                continue;

            free_exists = true;
            if (student[s].next >= NUM_ADVISORS) continue;

            int a_id = student[s].preference[student[s].next++];
            Advisor* const a = &advisor[a_id];

            if (a->count < MAX_CAPACITY) {
                a->matches[a->count++] = s;
                student[s].matched_to = a_id;
            }
            else {
                int worst_idx = 0;
                for (int i = 1; i < a->count; i++) {
                    if (advisor_rank[a_id][a->matches[i]] > advisor_rank[a_id][a->matches[worst_idx]]) {
                        worst_idx = i;
                    }
                }
                int worst_student = a->matches[worst_idx];

                // If advisor prefers new student
                if (advisor_rank[a_id][s] < advisor_rank[a_id][worst_student]) {
                    a->matches[worst_idx] = s;
                    student[s].matched_to = a_id;
                    student[worst_student].matched_to = -1;
                }
            }
        }
    }
}

void print_matching(const Student student[], const Advisor advisor[]) {
    printf("\nFinal Matching:");
    for (int a = 0; a < NUM_ADVISORS; a++) {
        printf("\nAdvisor %d -> ", a);
        for (int s = 0; s < advisor[a].count; s++) {
            printf("Student %d ", advisor[a].matches[s]);
        }
    }
}


int main(int argc, char* argv[]) {
    if (argc != 3){
        printf("Usage: %s <students> <advisors>\n", argv[0]);
        return 1;
    }

    NUM_STUDENTS = atoi(argv[1]);
    NUM_ADVISORS = atoi(argv[2]);
    MAX_CAPACITY = (NUM_STUDENTS - 1)/NUM_ADVISORS + 1;

    srand(time(NULL));
    Student student[NUM_STUDENTS];

    for (int s = 0; s < NUM_STUDENTS; s++) {
        student[s].preference = (int *) calloc (NUM_ADVISORS, sizeof(int));
        student[s].next = 0;
        student[s].matched_to = -1;
        
        for (int a = 0; a < NUM_ADVISORS; a++)
            student[s].preference[a] = a;
    }

    for (int s = 0; s < NUM_STUDENTS; s++)  // Random Shuffle
        for (int a = NUM_ADVISORS - 1; a > 0; a--) {
            int k = rand() % (a + 1);
            int temp = student[s].preference[a];
            student[s].preference[a] = student[s].preference[k];
            student[s].preference[k] = temp;
        }

    printf("\nPreference:");
    long long student_rank[NUM_STUDENTS][NUM_ADVISORS][2];
    long long student_rank_commit[NUM_STUDENTS][NUM_ADVISORS];
    for (int s = 0; s < NUM_STUDENTS; s++) {
        printf("\nStudent %d-> ", s);
        for (int a = 0; a < NUM_ADVISORS; a++) {
            long long random = rand() % (P - 1);
            student_rank[s][student[s].preference[a]][0] = a;
            student_rank[s][student[s].preference[a]][1] = random;
            student_rank_commit[s][student[s].preference[a]] = commit(a, random);
            printf("%d ", student[s].preference[a]);
        }
    }

    Advisor advisor[NUM_ADVISORS];
    for (int a = 0; a < NUM_ADVISORS; a++) {
        advisor[a].preference = (int *) calloc (NUM_STUDENTS, sizeof(int));
        advisor[a].matches = (int *) calloc (MAX_CAPACITY, sizeof(int));
        advisor[a].count = 0;
    }


    // Setup Phase
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in address;
    int addrlen = sizeof(address);
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    bind(server_fd, (struct sockaddr*) &address, sizeof(address));
    listen(server_fd, NUM_ADVISORS);
    printf("\n[Server] Listening on port %d for %d Advisors...\n", PORT, NUM_ADVISORS);

    int connect = 0;        // Number of advisor connected
    int advisor_socket[NUM_ADVISORS];
    
    while (connect < NUM_ADVISORS) {
        int sock = accept(server_fd, (struct sockaddr*) &address, (socklen_t*) &addrlen);
        if (sock < 0) continue;

        int a_id;
        if (read(sock, &a_id, sizeof(int)) <= 0) {
            close(sock);
            continue;
        }
        if (a_id < 0 || a_id >= NUM_ADVISORS) {
            close(sock);
            continue;
        }

        advisor_socket[a_id] = sock;
        printf("[Server] Connected with Advisor %d\n", a_id);
        connect++;
    }

    // Execution Phase
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int a = 0; a < NUM_ADVISORS; a++) {
        write(advisor_socket[a], student_rank_commit, NUM_STUDENTS * NUM_ADVISORS * sizeof(int));
        read(advisor_socket[a], advisor[a].preference, NUM_STUDENTS * sizeof(int));
    }
    
    int advisor_rank[NUM_ADVISORS][NUM_STUDENTS];
    for (int a = 0; a < NUM_ADVISORS; a++)
        for (int s = 0; s < NUM_STUDENTS; s++)
            advisor_rank[a][advisor[a].preference[s]] = s;

    gale_shapley(student, advisor, advisor_rank);
    print_matching(student, advisor);

    int matching[NUM_STUDENTS];
    for (int s = 0; s < NUM_STUDENTS; s++)
        matching[s] = student[s].matched_to;

    if (EVIL)
        for (int s = NUM_STUDENTS - 1; s >= 0; s -= 2) {    // Random Shuffle
            int j = rand() % (s + 1);
            int temp = matching[s];
            matching[s] = matching[j];
            matching[j] = temp;
        }

    int error = 0, verify;
    for (int a = 0; a < NUM_ADVISORS; a++) {
        long long bit_commit_d[NUM_STUDENTS][K], bit_commit_r[NUM_STUDENTS][K];
        long long proofA[NUM_STUDENTS][K][2], proofB[NUM_STUDENTS][K][2][2];
        int i = 0;
        for (int j = 0; j < NUM_STUDENTS && i < MAX_CAPACITY; j++)
        {
            int s = advisor[a].preference[j];
            if (matching[s] == a)
                i++;
            else
                prove_greater_A(student_rank[s][a][0], student_rank[s][matching[s]][0], student_rank[s][a][1], student_rank[s][matching[s]][1], bit_commit_r[s], bit_commit_d[s], proofA[s], proofB[s]);
        }

        write(advisor_socket[a], matching, sizeof(matching));
        write(advisor_socket[a], bit_commit_d, sizeof(bit_commit_d));
        write(advisor_socket[a], proofA, sizeof(proofA));

        long long c;
        read(advisor_socket[a], &c, sizeof(long long));
        i = 0;
        for (int j = 0; j < NUM_STUDENTS && i < MAX_CAPACITY; j++)
        {
            int s = advisor[a].preference[j];
            if (matching[s] == a)
                i++;
            else
                schnorr_proof_B(student_rank[s][a][0] - student_rank[s][matching[s]][0], bit_commit_r[s], c, proofB[s]);
        }
        write(advisor_socket[a], proofA, sizeof(proofA));

        read(advisor_socket[a], &verify, sizeof(int));
        if (verify == 0)
            error = 1;
        close(advisor_socket[a]);
    }

    close(server_fd);
    clock_gettime(CLOCK_MONOTONIC, &end);
    double time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    if (error)
        printf("\n\nVerification Failed");
    else
        printf("\n\nVerification Passed");
    printf("\nTime taken: %.6f seconds\n", time_taken);
    return 0;
}
