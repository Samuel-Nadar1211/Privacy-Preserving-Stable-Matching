pragma circom 2.1.0;

include "circomlib/circuits/comparators.circom";

template Stability(n_s, n_a) {
    signal input matching[n_s];
    signal input s_rank[n_s][n_a];
    signal input a_rank[n_a][n_s];
    signal input worst_match_rank[n_a];

    signal is_match[n_s][n_a];
    signal current_rank[n_s];   // s_rank[s][matching[s]]
    signal acc[n_s][n_a + 1];

    component eq[n_s][n_a];
    component s_pref_better[n_s][n_a];
    component a_pref_better[n_s][n_a];

    for (var s = 0; s < n_s; s++) {
        for (var a = 0; a < n_a; a++) {
            eq[s][a] = IsEqual();
            eq[s][a].in[0] <== matching[s];
            eq[s][a].in[1] <== a;
            is_match[s][a] <== eq[s][a].out;
        }
    }

    for (var s = 0; s < n_s; s++) {
        acc[s][0] <== 0;
        for (var a = 0; a < n_a; a++) {
            acc[s][a + 1] <== acc[s][a] + is_match[s][a] * s_rank[s][a];
        }
        current_rank[s] <== acc[s][n_a];
    }

    for (var s = 0; s < n_s; s++) {
        for (var a = 0; a < n_a; a++) {
            s_pref_better[s][a] = LessThan(12);
            s_pref_better[s][a].in[0] <== s_rank[s][a];
            s_pref_better[s][a].in[1] <== current_rank[s];

            a_pref_better[s][a] = LessThan(12);
            a_pref_better[s][a].in[0] <== a_rank[a][s];
            a_pref_better[s][a].in[1] <== worst_match_rank[a];

            s_pref_better[s][a].out * a_pref_better[s][a].out === 0;
        }
    }
}

// component main {public [matching]} = Stability(15, 4);
