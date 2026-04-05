#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <time.h>
#include "pedersen.h"
#include "schnorr.h"

#define PORT 8080

int a_id;
int NUM_STUDENTS;
int NUM_ADVISORS;
int MAX_CAPACITY;

int verify (int student_rank_commit[][NUM_ADVISORS], int preference[], int matching[], long long bit_commit_d[][K], long long c, long long proofA[][K][2], long long proofB[][K][2][2]) {       // Verify Stability of Matching
    int i = 0;
    for (int j = 0; j < NUM_STUDENTS && i < MAX_CAPACITY; j++) {
        int s = preference[j];
        if (matching[s] == a_id)
            i++;
        else if (verify_greater(student_rank_commit[s][a_id], student_rank_commit[s][matching[s]], bit_commit_d[s], c, proofA[s], proofB[s]))        // Prefers a_id over matched
            return 0;
    }
    return 1;
}

int main(int argc, char* argv[]) {
    if (argc != 5) {
        printf("Usage: %s <server_ip> <advisor_id> <students> <advisors>\n", argv[0]);
        return 1;
    }

    char* server_ip = argv[1];
    a_id = atoi(argv[2]);
    NUM_STUDENTS = atoi(argv[3]);
    NUM_ADVISORS = atoi(argv[4]);
    MAX_CAPACITY = (NUM_STUDENTS - 1) / NUM_ADVISORS + 1;

    srand(time(NULL) + a_id);
    int student_rank_commit[NUM_STUDENTS][NUM_ADVISORS];
    int preference[NUM_STUDENTS];

    for (int s = 0; s < NUM_STUDENTS; s++)
        preference[s] = s;

    for (int s = NUM_STUDENTS - 1; s > 0; s--) {    // Random Shuffle
        int j = rand() % (s + 1);
        int temp = preference[s];
        preference[s] = preference[j];
        preference[j] = temp;
    }

    printf("[Advisor %d] Preferences: ", a_id);
    for (int s = 0; s < NUM_STUDENTS; s++)
        printf ("%d ", preference[s]);

    // Setup Phase
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in serv_addr;
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    inet_pton(AF_INET, server_ip, &serv_addr.sin_addr);

    if (connect(sock, (struct sockaddr*) &serv_addr, sizeof(serv_addr)) < 0) {
        printf("Connection failed\n");
        return 1;
    }
    write(sock, &a_id, sizeof(int));
    
    // Execution Phase
    read(sock, student_rank_commit, sizeof(student_rank_commit));
    write(sock, preference, NUM_STUDENTS * sizeof(int));

    int matching[NUM_STUDENTS];
    long long bit_commit_d[NUM_STUDENTS][K], proofA[NUM_STUDENTS][K][2], proofB[NUM_STUDENTS][K][2][2];
    read(sock, matching, sizeof(matching));
    read(sock, bit_commit_d, sizeof(bit_commit_d));
    read(sock, proofA, sizeof(proofA));
    
    long long c = rand() % (P - 1);
    write(sock, &c, sizeof(long long));
    read(sock, proofB, sizeof(proofB));

    int count = 0, flag;
    printf("\n[Advisor %d] Final Assigned Students:\n", a_id);
    for (int s = 0; s < NUM_STUDENTS; s++)
        if (matching[s] == a_id){
            printf("Student %d\n", s);
            count++;
        }
    
    if (count > (NUM_STUDENTS - 1)/NUM_ADVISORS + 1) {
        flag = 0;
        printf("Number of students assigned exceed max capacity\n");
    }
    else {
        flag = verify(student_rank_commit, preference, matching, bit_commit_d, c, proofA, proofB);
        if (flag == 0)
            printf("Matching is not stable\n");
        else
            printf("Matching is stable\n");
    }

    write(sock, &flag, sizeof(int));
    close(sock);

    return 0;
}
