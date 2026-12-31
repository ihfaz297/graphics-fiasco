import os
ROOT=os.environ["BHS_ROOT"].rstrip("/")+"/"
import numpy as np,pandas as pd
from scipy.stats import binomtest
R=ROOT;S=R+'z2/BHS/transformer_and_ensemble_models/single_pass_review/'
c=pd.read_csv(R+'work/classical_test_preds.csv');y=c.y.values-1
P={k:c[k].values-1 for k in c.columns[2:]}
M=['banglishbert','banglabert','muril','banglahatebert','mbert','xlm_roberta']
pr={m:np.load(S+f'test_probabilities_{m}.npy') for m in M}
P.update({m:p.argmax(1) for m,p in pr.items()});P['ENS']=np.mean(list(pr.values()),0).argmax(1)
def mf(y,p):
    cm=np.bincount(y*6+p,minlength=36).reshape(6,6);return np.mean(2*np.diag(cm)/np.maximum(cm.sum(0)+cm.sum(1),1))
rng=np.random.default_rng(0);I=rng.integers(0,len(y),(4000,len(y)))
B={k:np.array([mf(y[i],p[i]) for i in I]) for k,p in P.items()}
for k in P:print(k.ljust(32),'%.4f [%.3f, %.3f]'%(mf(y,P[k]),*np.percentile(B[k],[2.5,97.5])))
def cmp(a,b):
    d=B[a]-B[b];ra=P[a]==y;rb=P[b]==y;n1=int((ra&~rb).sum());n2=int((~ra&rb).sum())
    print(f'{a} - {b}: dF1 {mf(y,P[a])-mf(y,P[b]):+.4f} CI [{np.percentile(d,2.5):+.3f},{np.percentile(d,97.5):+.3f}] McNemar {n1}/{n2} p={binomtest(n1,n1+n2).pvalue:.4g}')
s='Linear SVM|combined';l='Logistic Regression|character'
for a,b in [('ENS','banglabert'),('ENS','banglishbert'),('ENS',s),('banglabert',s),('banglabert',l),('banglishbert',s),('mbert',s),(s,'xlm_roberta'),(l,'xlm_roberta'),(s,'banglahatebert'),('Linear SVM|character','Linear SVM|word'),(l,'Logistic Regression|word')]:cmp(a,b)
print('mean train loss final epoch by model');import re
t=open(R+'txt/out1.txt').read();L={}
for m,f,e,v in re.findall(r'\[(\w+) \| fold (\d) \| epoch (\d)\] train CORN loss=([\d.]+)',t):L.setdefault(m,{}).setdefault(int(e),[]).append(float(v))
for m in L:print(m,[round(np.mean(L[m][e]),3) for e in range(1,6)],len(L[m][5]))
pd.DataFrame({m:[np.mean(L[m][e]) for e in range(1,6)] for m in L}).to_csv(R+'work/loss.csv',index=False)
# failure class for false: adjacent vs L3 absorbtion for ensemble
cm=np.bincount(y*6+P['ENS'],minlength=36).reshape(6,6);print(cm,'errors',cm.sum()-np.trace(cm),'within L1-3',cm[:3,:3].sum()-np.trace(cm[:3,:3]))
for k in [s,'banglabert','ENS']:
    q=np.bincount(y*6+P[k],minlength=36).reshape(6,6);print(k,(2*np.diag(q)/(q.sum(0)+q.sum(1))).round(3))
