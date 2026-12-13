import numpy as np

f32 = np.float32
def qfit(name, fun, lo, hi, degs=(4,5,6)):
    a = np.linspace(lo, hi, 200001)
    y = fun(a)
    print(f"== {name} on [0,{hi}] ==")
    for d in degs:
        c = np.polyfit(a, y, d)  # highest first
        pred = np.polyval(c, a)
        err = np.max(np.abs(pred - y))
        coeffs_low_first = list(reversed(c))
        print(f" deg{d} maxabs={err:.3e} coeffs(low->high)={['%.9g'%v for v in coeffs_low_first]}")

# q(a)=sigmoid(-a), a>=0 ; Phi(-a)
qfit("sigmoid(-a)", lambda a: 1/(1+np.exp(a)), 0, 8)
qfit("sigmoid(-a)", lambda a: 1/(1+np.exp(a)), 0, 6)
from math import erf, sqrt
Phi = lambda a: 0.5*(1-np.vectorize(erf)(a/np.sqrt(2)))
qfit("Phi(-a)", Phi, 0, 4)
qfit("Phi(-a)", Phi, 0, 5)

# sqrt(1+u), u in [0,1], minimax-ish LSQ poly in u
u = np.linspace(0,1,200001); s=np.sqrt(1+u)
print("== sqrt(1+u) poly in u ==")
for d in (3,4,5,6):
    c=np.polyfit(u,s,d); p=np.polyval(c,u)
    rel=np.max(np.abs(p-s)/s)
    print(f" deg{d} maxrel={rel:.3e} maxabs={np.max(np.abs(p-s)):.3e} coeffs(low->high)={['%.9g'%v for v in reversed(c)]}")
