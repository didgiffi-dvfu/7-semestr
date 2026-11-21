"""Запуск: MPLCONFIGDIR=/tmp/opt-mpl python3 code.py; нужны numpy, matplotlib.
Перезаписывает только результаты.tex и графики лабораторной.
"""
from pathlib import Path
from fractions import Fraction
import numpy as np
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

HERE = Path(__file__).resolve().parent
EPS = 1e-6
MAX_ITER = 100000

def solve(A, b, x0, method):
    x = x0.copy()
    calls = grads = 0
    def f(z):
        nonlocal calls
        calls += 1
        return float(0.5*z@A@z+b@z)
    def grad(z):
        nonlocal grads
        grads += 1
        return A@z+b
    # Общий внешний критерий проверки; не участвует в выборе шагов Хука--Дживса.
    lam = np.linalg.eigvalsh(A)[0]
    star = np.linalg.solve(A, -b)
    history = [float(0.5*(x-star)@A@(x-star))]
    h = 1.0
    status = 'limit'
    def explore(base, value):
        y = base.copy()
        for i in range(3):
            for sign in (1, -1):
                trial = y.copy()
                trial[i] += sign*h
                ft = f(trial)
                if ft < value:
                    y, value = trial, ft
                    break
        return y, value
    fx = f(x) if method == 'HJ' else None
    for k in range(MAX_ITER+1):
        # Невязку для аудита считаем отдельно от вызовов градиента метода.
        if np.linalg.norm(A@x+b) <= lam*EPS:
            status = 'ok'
            break
        if k == MAX_ITER:
            break
        if method == 'GD':
            g = grad(x)
            x -= (g@g)/(g@A@g)*g
        elif method == 'CD':
            for i in range(3):
                g = grad(x)
                x[i] -= g[i]/A[i,i]
        else:
            y, fy = explore(x, fx)
            if fy < fx:
                # Образцовый шаг с gamma=1 и исследованием вокруг него.
                p = y+(y-x)
                fp = f(p)
                z, fz = explore(p, fp)
                x, fx = (z, fz) if fz < fy else (y, fy)
            else:
                h *= 0.5
                if h < 1e-12:
                    status = 'step'
                    break
        history.append(float(0.5*(x-star)@A@(x-star)))
    return dict(x=x, iterations=k, calls=calls, grads=grads,
                residual=float(np.linalg.norm(A@x+b)),
                error=float(np.linalg.norm(x-star)), history=history, status=status)

def rational_tex(value):
    # The chosen inputs are rational. Recover a compact exact representation
    # for the report; reject values that cannot be reconstructed accurately.
    q = Fraction(float(value)).limit_denominator(1000000)
    assert abs(float(q)-float(value)) < 1e-12
    if q.denominator == 1:
        return str(q.numerator)
    sign = '-' if q < 0 else ''
    return sign+r'\frac{'+str(abs(q.numerator))+'}{'+str(q.denominator)+'}'


def scientific_tex(value):
    mantissa, exponent = f'{value:.2e}'.split('e')
    return '$'+mantissa+r'\cdot10^{'+str(int(exponent))+'}$'


def matrix_tex(a):
    return r'\begin{pmatrix}'+r'\\'.join(
        ' & '.join(rational_tex(v) for v in row) for row in a
    )+r'\end{pmatrix}'


def main():
    (HERE/'графики').mkdir(exist_ok=True)
    # Ортогональная рациональная матрица, Q^T Q = I.
    Q = np.array([[1,2,2],[2,1,-2],[-2,2,-1]], dtype=float)/3
    assert np.allclose(Q.T@Q, np.eye(3))
    b = np.array([-1.,2.,-3.])
    spectra = [(1,1.5,2),(1,2,3),(1,2.5,4),(1,4,10),(1,7,15),(1,10,20)]
    chunks = [r'\section*{Исходные данные и измеренные результаты}',
              r'$b=(-1,2,-3)^{\mathsf T}$; $A_j=Q D_j Q^{\mathsf T}$.',
              r'\[Q=\frac13\begin{pmatrix}1&2&2\\2&1&-2\\-2&2&-1\end{pmatrix},\qquad Q^{\mathsf T}Q=I.\]',
              r'$x^{(0)}_{\rm near}=x_*+0.1(1,-1,1)^{\mathsf T}$, $x^{(0)}_{\rm far}=x_*+10(1,-1,1)^{\mathsf T}$. Старты определены относительно аналитического решения только для контролируемого эксперимента.']
    all_results = []
    for j, spec in enumerate(spectra, 1):
        A = Q@np.diag(spec)@Q.T
        star = np.linalg.solve(A,-b)
        assert np.linalg.eigvalsh(A)[0] > 0
        fs = float(0.5*b@star)
        chunks += [rf'\clearpage\subsection*{{Матрица {j}}}',
                   '$D_{'+str(j)+'}=\\operatorname{diag}('+','.join(map(str,spec))+r')$, $\kappa_2='+str(spec[-1])+r'$.',
                   r'\['+'A_{'+str(j)+'}='+matrix_tex(A)+r'\]',
                   r'\['+'x_*='+matrix_tex(star[:,None])+r',\quad f_*='+rational_tex(fs)+r'\]']
        chunks += [r'{\small\setlength{\tabcolsep}{4pt}\begin{longtable}{llrrrrr}',
                   r'Старт & Метод & Итерации & $N_f$ & $N_g$ & $\|x-x_*\|$ & $\|Ax+b\|$\\\hline']
        fig, axes = plt.subplots(1,2,figsize=(10,3.7))
        for ax,(name,scale) in zip(axes,[('near',0.1),('far',10)]):
            for method in ['GD','CD','HJ']:
                r = solve(A,b,star+scale*np.array([1.,-1.,1.]),method)
                all_results.append((j,name,method,r))
                if r['status'] != 'ok':
                    raise RuntimeError((j,name,method,r['status'],r['error']))
                assert r['error'] <= EPS*1.001
                assert np.all(np.diff(r['history']) <= 1e-10)
                chunks.append(f"{name} & {method} & {r['iterations']} & {r['calls']} & {r['grads']} & {scientific_tex(r['error'])} & {scientific_tex(r['residual'])}"+r'\\')
                ax.semilogy(range(len(r['history'])),np.maximum(r['history'],1e-30),label=method)
            ax.set(title=name,xlabel='Iteration / cycle',ylabel='f(x) - f*')
            ax.grid(True,alpha=.3)
            ax.legend()
        chunks += [r'\end{longtable}}',rf'\noindent\includegraphics[width=\linewidth]{{графики/matrix_{j}.png}}']
        fig.tight_layout()
        fig.savefig(HERE/'графики'/f'matrix_{j}.png',dpi=160)
        plt.close(fig)
    chunks.append(r'\clearpage\subsection*{Анализ выполненных запусков}')
    for method in ['GD','CD','HJ']:
        lo=[r['iterations'] for j,n,m,r in all_results if m==method and j<=3]
        hi=[r['iterations'] for j,n,m,r in all_results if m==method and j>3]
        chunks.append(f"{method}: диапазон числа итераций в первой группе {min(lo)}--{max(lo)}, во второй {min(hi)}--{max(hi)}.\\par")
    for method in ['GD','CD','HJ']:
        near=[r['iterations'] for j,n,m,r in all_results if m==method and n=='near']
        far=[r['iterations'] for j,n,m,r in all_results if m==method and n=='far']
        chunks.append(f"{method}: среднее число итераций для близкого старта {np.mean(near):.1f}, для далёкого {np.mean(far):.1f}.\\par")
    chunks.append(r'Все 36 запусков достигли общего критерия. Числа относятся к выбранным матрицам, направлениям старта и настройкам; они не устанавливают универсального ранжирования методов. У Хука--Дживса нет вычислений градиента при поиске, однако внешний контроль невязки использует $A$ и $b$. Значения функции и градиенты, вычисленные исключительно для контроля и построения графиков, в $N_f,N_g$ не входят. Сравнение времени по этим счётчикам без учёта стоимости линейной алгебры некорректно.')
    (HERE/'03_Результаты.tex').write_text('\n'.join(chunks)+'\n')
    print(f'Completed {len(all_results)} runs; all error bounds and monotonicity checks passed.')

if __name__ == '__main__':
    main()
