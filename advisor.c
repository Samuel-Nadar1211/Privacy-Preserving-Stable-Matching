#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <time.h>

#define PORT 8080

int a_id;
int NUM_STUDENTS;
int NUM_ADVISORS;
int MAX_CAPACITY;

int verify (int student_rank[][NUM_ADVISORS], int preference[], int matching[]) {       // Verify Stability of Matching
    int i = 0;
    for (int j = 0; j < NUM_STUDENTS && i < MAX_CAPACITY; j++) {
        int s = preference[j];
        if (matching[s] == a_id)
            i++;
        else if (student_rank[s][matching[s]] > student_rank[s][a_id])        // Prefers a_id over matched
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
    int student_rank[NUM_STUDENTS][NUM_ADVISORS];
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
    read(sock, student_rank, sizeof(student_rank));
    write(sock, preference, NUM_STUDENTS * sizeof(int));

    int matching[NUM_STUDENTS];
    read(sock, matching, NUM_STUDENTS * sizeof(int));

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
        flag = verify(student_rank, preference, matching);
        if (flag == 0)
            printf("Matching is not stable\n");
        else
            printf("Matching is stable\n");
    }

    write(sock, &flag, sizeof(int));
    close(sock);

    return 0;
}
