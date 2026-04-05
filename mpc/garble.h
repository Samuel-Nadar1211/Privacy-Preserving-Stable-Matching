#ifndef GARBLE_H
#define GARBLE_H

typedef struct {
    int num_students;
    int num_advisors;
    int* student_prefs;
    int* student_rank;
    int* advisor_prefs;
    int* advisor_rank;
    int* matching;
    int is_stable;
} protocolIO;

void gale_shapley_obliv(void* args);
void verify_stability(void* args);

#endif