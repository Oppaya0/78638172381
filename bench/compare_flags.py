import json
def load(p):
    d=json.load(open(p)); return {(r['family'],r['tier'],r['implementation']):r for r in d['results']}
novec=load('bench/native_bench_results_clang.json'); vec=load('bench/native_bench_results_clang_vec.json')
worse=[]
print(f"{'kernel':<26}{'impl':<10}{'novec':>8}{'vec':>8}{'delta%':>8}")
for k in sorted(novec):
    a,b=novec[k]['ns_per_element'],vec[k]['ns_per_element']
    if k[2] in ('AVX-512','AVX2'):
        d=(b-a)/a*100
        if d>3: worse.append((k,a,b))
        print(f"{k[0]+' '+k[1]:<26}{k[2]:<10}{a:>8.4f}{b:>8.4f}{d:>+8.1f}")
print('Scalar/std (should improve or match):')
for k in sorted(novec):
    if k[2] in ('Scalar','Standard <cmath>'):
        a,b=novec[k]['ns_per_element'],vec[k]['ns_per_element']
        print(f"{k[0]+' '+k[1]:<26}{k[2]:<10}{a:>8.4f}{b:>8.4f}{(b-a)/a*100:>+8.1f}")
print('AVX regressions >3%:',worse)
