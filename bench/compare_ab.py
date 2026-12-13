import json
def load(p):
    d=json.load(open(p)); return {(r['family'],r['tier'],r['implementation']):r for r in d['results']}, d.get('compiler')
c,cc=load('bench/native_bench_results_clang.json'); m,mc=load('bench/native_bench_results_msvc.json')
print('clang json compiler field:',cc,'| msvc:',mc)
print(f"{'kernel':<28}{'impl':<10}{'msvc ns':>10}{'clang ns':>10}{'msvc sp':>9}{'clang sp':>10}")
for k in sorted(c):
    if k[0] in ('fast_silu','fast_hypot','fast_pow'):
        print(f"{k[0]+' '+k[1]:<28}{k[2]:<10}{m[k]['ns_per_element']:>10.4f}{c[k]['ns_per_element']:>10.4f}{m[k]['speedup_vs_std']:>9.2f}{c[k]['speedup_vs_std']:>10.2f}")
print()
print('--- AVX512 vs AVX2 (ns/elem, lower=better) ---')
for fam in ('fast_silu','fast_hypot','fast_pow','fast_gelu','fast_sigmoid'):
    for tier in ('Ultra-Fast','Balanced','High-Prec'):
        for name,d in (('MSVC',m),('Clang',c)):
            a=d.get((fam,tier,'AVX2')); b=d.get((fam,tier,'AVX-512'))
            if a and b: print(f"{fam} {tier:<11} {name:<6} AVX2={a['ns_per_element']:.4f} AVX512={b['ns_per_element']:.4f} ratio={b['ns_per_element']/a['ns_per_element']:.2f}x")
