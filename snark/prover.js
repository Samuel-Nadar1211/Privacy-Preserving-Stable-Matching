const snarkjs = require("snarkjs");
const fs = require("fs");
const { performance } = require("perf_hooks");

async function run() {
    const inputData = JSON.parse(fs.readFileSync("input.json"));
    const vKey = JSON.parse(fs.readFileSync("verification_key.json"));

    console.log("--- Generating Proof ---");
    const startProve = performance.now();
    
    const { proof, publicSignals } = await snarkjs.groth16.fullProve(
        inputData,
        "verify_js/verify.wasm",
        "stability_final.zkey"
    );

    const endProve = performance.now();
    const provingTime = (endProve - startProve) / 1000;

    fs.writeFileSync("proof.json", JSON.stringify(proof, null, 1));
    fs.writeFileSync("public.json", JSON.stringify(publicSignals, null, 1));
    
    console.log("--- Verifying Proof ---");
    const startVerify = performance.now();

    const res = await snarkjs.groth16.verify(vKey, publicSignals, proof);

    const endVerify = performance.now();
    const verificationTime = (endVerify - startVerify) / 1000;

    console.log("-----------------------------------------");
    if (res === true) {
        console.log("RESULT: Verification PASSED. The matching is STABLE.");
    } else {
        console.log("RESULT: Verification FAILED. The matching is UNSTABLE.");
    }
    console.log(`Proving Time:      ${provingTime.toFixed(6)} seconds`);
    console.log(`Verification Time: ${verificationTime.toFixed(6)} seconds`);
    console.log("-----------------------------------------");

    process.exit(0);
}

run().catch((err) => {
    console.error(err);
    process.exit(1);
});
