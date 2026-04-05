# Privacy-Preserving-Stable-Matching

## Modes

- Plain 
- Zero-Knowledge Proofs
- Non-Interactive Zero-Knowledge
- SNARK
- Secure Multi-Party Computation

## Requirements

- GCC
- Linux environment (tested on Ubuntu) 
- tmux  
sudo apt install tmux

---

### For NIZK
- OpenSSL  
sudo apt install libssl-dev  

---

### For SNARK
- Node.js  
- snarkjs  
- circom  

---

### For MPC
- Docker  
- Obliv-C (to be installed via git clone inside Docker container)  

Ensure Docker container is available:  
docker ps -a  
sudo docker start \<name\>

---

## Usage

Run all modes using:

./run.sh \<num_students\> \<num_advisors\> \<mode\>

### \<mode\>

plain        → Standard Many-to-one Gale–Shapley  
zk           → Interactive Zero-Knowledge  
nizk         → Non-interactive ZK (Fiat-Shamir)  
snark        → SNARK-based proof system  
verify_mpc   → MPC-based stability verification  
compute_mpc  → MPC-based matching computation  

---

