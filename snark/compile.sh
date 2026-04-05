#!/bin/bash

# snarkjs powersoftau new bn128 24 pot24_0000.ptau -v
# snarkjs powersoftau contribute pot24_0000.ptau pot14_0001.ptau --name="first contribution" -v
# snarkjs powersoftau prepare phase2 pot24_0001.ptau pot24_final.ptau -v

circom verify.circom --r1cs --wasm --sym --c -l node_modules
snarkjs groth16 setup verify.r1cs pot20_final.ptau stability_0000.zkey
snarkjs zkey contribute stability_0000.zkey stability_final.zkey --name="Stable Matching" -v <<< "inspires"
snarkjs zkey export verificationkey stability_final.zkey verification_key.json

# snarkjs r1cs info verify.r1cs
# wc -c < proof.json
