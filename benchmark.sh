#!/bin/bash

set -euo pipefail

REPS=5
THREADS=(1 2 4 8 16)
SIZES=(20000)
PROBS=(1.0 0.05 0.01 0.001)



echo "impl,V,p,T,rep,time_s" > result.csv



for V in "${SIZES[@]}"; do
  for p in "${PROBS[@]}"; do
    for T in "${THREADS[@]}"; do
      for rep in $(seq 1 $REPS); do
        t=$(./par-csr-opt "$V" "$T" "$p" | awk -F'time=' '{print $2}' | awk '{print $1}')
        echo "par-csr-opt,$V,$p,$T,$rep,$t" >> result.csv
      done
    done
  done
done

echo "Done. Results in result.csv"
