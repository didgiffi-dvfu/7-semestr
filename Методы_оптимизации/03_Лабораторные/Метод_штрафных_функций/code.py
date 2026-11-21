"""Quadratic exterior penalty experiment. Requires NumPy and Matplotlib.
Run: python3 code.py. Outputs only results.tex and figures/convergence.png.
"""
from pathlib import Path
import os
import tempfile
os.environ.setdefault('MPLCONFIGDIR', str(Path(tempfile.gettempdir())/'penalty-mpl'))
import numpy as np
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parent
CENTER = np.array([1.0, 2.0])
H = np.diag([2.0, 4.0])
A = np.array([1.0, 1.0])
TARGET = 1.0
EXACT = np.array([-1.0/3.0, 4.0/3.0])
FEAS_TOL = 1e-6
INNER_TOL = 1e-7
MAX_OUTER = 10
MAX_INNER = 20


def objective(x):
    d = x-CENTER
    return float(0.5*d@H@d)


def violation(x):
    return float(A@x-TARGET)


def penalized(x, r):
    return objective(x)+0.5*r*violation(x)**2


def gradient(x, r):
    return H@(x-CENTER)+r*violation(x)*A


def hessian(r):
    return H+r*np.outer(A, A)


def newton(x0, r):
    """Newton with Armijo backtracking; no analytic minimizer is used."""
    x = x0.copy()
    B = hessian(r)
    for step in range(MAX_INNER+1):
        g = gradient(x, r)
        if np.linalg.norm(g, ord=np.inf) <= INNER_TOL:
            return x, step
        if step == MAX_INNER:
            break
        direction = np.linalg.solve(B, -g)
        slope = float(g@direction)
        if slope >= 0:
            raise RuntimeError('Newton direction is not a descent direction')
        alpha = 1.0
        current = penalized(x, r)
        for _ in range(60):
            trial = x+alpha*direction
            # A rounding allowance is useful near the quadratic minimum.
            allowance = 10*np.finfo(float).eps*max(1.0, abs(current))
            if penalized(trial, r) <= current+1e-4*alpha*slope+allowance:
                x = trial
                break
            alpha *= 0.5
        else:
            raise RuntimeError('Line search failed')
    raise RuntimeError(f'Inner solve failed for r={r:g}')


def run():
    rows = []
    x = np.zeros(2)
    r = 1.0
    for _ in range(MAX_OUTER):
        x, steps = newton(x, r)
        h = violation(x)
        lam = r*h
        stationarity = np.linalg.norm(H@(x-CENTER)+lam*A, ord=np.inf)
        row = dict(r=r, x=x.copy(), h=abs(h), f=objective(x),
                   penalty=penalized(x, r), lam=lam, steps=steps,
                   error=float(np.linalg.norm(x-EXACT)),
                   cond=float(np.linalg.cond(hessian(r))), stat=float(stationarity))
        # Independent analytic checks; used only after the numerical solve.
        expected = np.array([1-4*r/(4+3*r), 2-2*r/(4+3*r)])
        assert np.linalg.norm(x-expected) < 1e-7
        assert abs(h-8/(4+3*r)) < 1e-10
        assert abs(row['f']-24*r*r/(4+3*r)**2) < 1e-7
        rows.append(row)
        if abs(h) <= FEAS_TOL and stationarity <= INNER_TOL:
            break
        r *= 10.0
    else:
        raise RuntimeError('Outer iteration limit reached')
    assert rows[-1]['error'] < FEAS_TOL
    assert all(b['h'] < a['h'] for a,b in zip(rows, rows[1:]))
    return rows


def save(rows):
    lines = [r'\subsection*{Численные результаты}',
             r'\begin{center}\small',
             r'\begin{tabular}{rrrrrr}',
             r'\toprule $r$ & $x_r$ & $y_r$ & $|h|$ & $f$ & $\|x_r-x_*\|_2$\\\midrule']
    for q in rows:
        lines.append(f"{q['r']:.0e} & {q['x'][0]:.8f} & {q['x'][1]:.8f} & {q['h']:.2e} & {q['f']:.8f} & {q['error']:.2e}"+r'\\')
    lines += [r'\bottomrule\end{tabular}\end{center}',
              r'\begin{center}\small\begin{tabular}{rrrrr}',
              r'\toprule $r$ & $\lambda_r$ & $\kappa_2(H_r)$ & $\|\nabla F_r\|_\infty$ & Шаги Ньютона\\\midrule']
    for q in rows:
        lines.append(f"{q['r']:.0e} & {q['lam']:.8f} & {q['cond']:.2e} & {q['stat']:.2e} & {q['steps']}"+r'\\')
    lines += [r'\bottomrule\end{tabular}\end{center}']
    lines.append(r'\begin{center}\includegraphics[width=\linewidth]{figures/convergence.png}\end{center}')
    (ROOT/'results.tex').write_text('\n'.join(lines)+'\n')
    (ROOT/'figures').mkdir(exist_ok=True)
    fig, axes = plt.subplots(1, 2, figsize=(10, 4))
    penalties = [q['r'] for q in rows]
    axes[0].loglog(penalties, [q['h'] for q in rows], 'o-', label='Constraint residual')
    axes[0].loglog(penalties, [q['error'] for q in rows], 's-', label='Solution error')
    axes[0].set(xlabel='Penalty r', ylabel='Absolute error')
    axes[0].legend()
    axes[1].loglog(penalties, [q['cond'] for q in rows], 'o-')
    axes[1].set(xlabel='Penalty r', ylabel='Hessian condition number')
    for ax in axes:
        ax.grid(True, which='both', alpha=0.3)
    fig.tight_layout()
    fig.savefig(ROOT/'figures'/'convergence.png', dpi=180)
    plt.close(fig)


if __name__ == '__main__':
    data = run()
    save(data)
    last = data[-1]
    print(f"OK: {len(data)} penalty solves; r={last['r']:.0e}; "
          f"feasibility={last['h']:.3e}; error={last['error']:.3e}")
