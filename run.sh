#!/bin/bash
set -e

if [ "$#" -ne 3 ]; then
    echo "Usage: $0 <students> <advisor> <mode>"
    echo "<mode> : plain | nizk | zk | snark | verify_mpc | compute_mpc"
    exit 1
fi
NUM_STUDENTS=$1
NUM_ADVISORS=$2

if [ "$3" = "plain" ]; then
    gcc -o server.out server.c
    gcc -o advisor.out advisor.c
elif [ "$3" = "nizk" ]; then
    gcc -o server.out zero_knowledge/server_nizk.c zero_knowledge/fs_schnorr.c zero_knowledge/pedersen.c -lssl -lcrypto
    gcc -o advisor.out zero_knowledge/advisor_nizk.c zero_knowledge/fs_schnorr.c zero_knowledge/pedersen.c -lssl -lcrypto
elif [ "$3" = "zk" ]; then
    gcc -o server.out zero_knowledge/server_zk.c zero_knowledge/schnorr.c zero_knowledge/pedersen.c
    gcc -o advisor.out zero_knowledge/advisor_zk.c zero_knowledge/schnorr.c zero_knowledge/pedersen.c
elif [ "$3" = "snark" ]; then
    cd snark
    gcc -o snark.out snark.c
    ./snark.out $NUM_STUDENTS $NUM_ADVISORS
    wc -c < proof.json
    cd ..
    exit 0
elif [[ "$3" == "verify_mpc" || "$3" == "compute_mpc" ]]; then
    sudo docker start tender_swirles
    tmux kill-session -t mpc_session 2>/dev/null || true
    tmux new-session -d -s mpc_session

    tmux send-keys -t mpc_session \
    "docker exec tender_swirles bash -c '
        cd /workspace;
        obliv-c/bin/oblivcc -O3 $3.c garble.oc -o mpc.out;
        ./mpc.out 1 $NUM_STUDENTS $NUM_ADVISORS
    '" C-m

    tmux split-window -t mpc_session
    tmux send-keys -t mpc_session \
    "docker exec tender_swirles bash -c '
        cd /workspace;
        ./mpc.out 2 $NUM_STUDENTS $NUM_ADVISORS
    '" C-m

    tmux select-layout -t mpc_session tiled
    tmux attach -t mpc_session
    exit 0
else
    echo "Invalid mode"
    echo "<mode> : plain | nizk | zk | snark | verify_mpc | compute_mpc"
    exit 1
fi

tmux kill-session -t gs_session 2>/dev/null || true
tmux new-session -d -s gs_session
tmux send-keys -t gs_session "./server.out $NUM_STUDENTS $NUM_ADVISORS" C-m

for ((i=0; i<NUM_ADVISORS; i++)); do
    tmux split-window -t gs_session
    tmux send-keys -t gs_session "./advisor.out 127.0.0.1 $i $NUM_STUDENTS $NUM_ADVISORS" C-m
    tmux select-layout -t gs_session tiled
done

tmux attach -t gs_session
