#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include <time.h>
#include <arpa/inet.h>
#include <sys/socket.h>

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


void generate_snark_json(int matching[], int student_rank[][NUM_ADVISORS], int advisor_rank[][NUM_STUDENTS]) {
    FILE *fp = fopen("input.json", "w");
    if (fp == NULL) {
        printf("Error opening file!\n");
        return;
    }

    fprintf(fp, "{\n");
    fprintf(fp, "  \"matching\": [");
    for (int s = 0; s < NUM_STUDENTS; s++) {
        fprintf(fp, "%d%s", matching[s], (s == NUM_STUDENTS - 1) ? "" : ", ");
    }
    fprintf(fp, "],\n");

    fprintf(fp, "  \"s_rank\": [\n");
    for (int s = 0; s < NUM_STUDENTS; s++) {
        fprintf(fp, "    [");
        for (int a = 0; a < NUM_ADVISORS; a++) {
            fprintf(fp, "%d%s", student_rank[s][a], (a == NUM_ADVISORS - 1) ? "" : ", ");
        }
        fprintf(fp, "]%s\n", (s == NUM_STUDENTS - 1) ? "" : ",");
    }
    fprintf(fp, "  ],\n");

    fprintf(fp, "  \"a_rank\": [\n");
    for (int a = 0; a < NUM_ADVISORS; a++) {
        fprintf(fp, "    [");
        for (int s = 0; s < NUM_STUDENTS; s++) {
            fprintf(fp, "%d%s", advisor_rank[a][s], (s == NUM_STUDENTS - 1) ? "" : ", ");
        }
        fprintf(fp, "]%s\n", (a == NUM_ADVISORS - 1) ? "" : ",");
    }
    fprintf(fp, "  ],\n");

    fprintf(fp, "  \"worst_match_rank\": [");
    for (int a = 0; a < NUM_ADVISORS; a++) {
        int worst = -1;
        int count = 0;
        for (int s = 0; s < NUM_STUDENTS && count < MAX_CAPACITY; s++) {
            if (matching[s] == a) {
                if (advisor_rank[a][s] > worst)
                    worst = advisor_rank[a][s];
                count++;
            }
        }
        if (count < MAX_CAPACITY)
            worst = NUM_STUDENTS;
        fprintf(fp, "%d%s", worst, (a == NUM_ADVISORS - 1) ? "" : ", ");
    }
    fprintf(fp, "]\n");
    fprintf(fp, "}\n");
    fclose(fp);
    printf("[System] input.json generated for SnarkJS\n");
}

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

    int student_rank[NUM_STUDENTS][NUM_ADVISORS];
    for (int s = 0; s < NUM_STUDENTS; s++)
        for (int a = 0; a < NUM_ADVISORS; a++)
            student_rank[s][student[s].preference[a]] = a;
    
    Advisor advisor[NUM_ADVISORS];
    for (int a = 0; a < NUM_ADVISORS; a++) {
        advisor[a].preference = (int *) calloc (NUM_STUDENTS, sizeof(int));
        advisor[a].matches = (int *) calloc (MAX_CAPACITY, sizeof(int));
        advisor[a].count = 0;

        for (int s = 0; s < NUM_STUDENTS; s++)
            advisor[a].preference[s] = s;
    }

    for (int a = 0; a < NUM_ADVISORS; a++)  // Random Shuffle
        for (int s = NUM_STUDENTS - 1; s > 0; s--) {
            int k = rand() % (s + 1);
            int temp = advisor[a].preference[s];
            advisor[a].preference[s] = advisor[a].preference[k];
            advisor[a].preference[k] = temp;
        }

    int advisor_rank[NUM_ADVISORS][NUM_STUDENTS];
    for (int a = 0; a < NUM_ADVISORS; a++)
        for (int s = 0; s < NUM_STUDENTS; s++)
            advisor_rank[a][advisor[a].preference[s]] = s;

    gale_shapley(student, advisor, advisor_rank);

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

    FILE* fptr = fopen("verify.circom", "w");
    fprintf(fptr, "pragma circom 2.1.0;\n");
    fprintf(fptr, "include \"stability.circom\";\n");
    fprintf(fptr, "component main {public [matching]} = Stability(%d, %d);", 
            NUM_STUDENTS, NUM_ADVISORS);
    fclose(fptr);

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    system("./compile.sh");
    generate_snark_json(matching, student_rank, advisor_rank);

    int status = system("node prover.js");
    if (status == 0) {
        printf("[Server] ZK-Stability Proof Verified Successfully.\n");
    } else {
        printf("[Server] ZK-Stability Proof Failed.\n");
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    double time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    printf("\n\nResult: Matching is %s\n", status ? "UNSTABLE" : "STABLE");
    printf("Time taken: %.6f seconds\n", time_taken);
    return 0;
}
