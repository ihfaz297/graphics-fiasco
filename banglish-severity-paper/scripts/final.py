"""Every number in the final paper: retrained BanglaHateBERT, classical models on the transformers' folds, ensembles."""
import os,re,sys
ROOT=os.environ["BHS_ROOT"].rstrip("/")+"/"
import numpy as np,pandas as pd
from scipy.stats import binomtest
S=ROOT+'z2/BHS/transformer_and_ensemble_models/single_pass_review/';W=ROOT+'work/'
M=['banglishbert','banglabert','muril','banglahatebert','mbert','xlm_roberta'];V=[m for m in M if m!='muril']
O=pd.read_csv(S+'oof_predictions.csv',keep_default_na=False);T=pd.read_csv(S+'test_predictions.csv',keep_default_na=False)
yo=O.Level.values-1;yt=T.Level.values-1;fo=O.fold.values
po={m:np.load(S+f'oof_probabilities_{m}.npy') for m in M};pt={m:np.load(S+f'test_probabilities_{m}.npy') for m in M}
old=(po['banglahatebert'].copy(),pt['banglahatebert'].copy())
for k in range(1,6):
    f=W+f'bhb_fixed_{k}.npy'
    if not os.path.exists(f):print('!!! INCOMPLETE fold',k);continue
    a=np.load(f);assert a.shape==((fo==k).sum(),6);po['banglahatebert'][fo==k]=a
a=np.load(W+'bhb_fixed_0.npy');assert a.shape==(len(yt),6);pt['banglahatebert']=a
np.save(W+'banglahatebert_fixed_oof.npy',po['banglahatebert']);np.save(W+'banglahatebert_fixed_test.npy',pt['banglahatebert'])
def cmx(y,p):return np.bincount(y*6+p,minlength=36).reshape(6,6)
def mf(y,p):
    q=cmx(y,p);return np.mean(2*np.diag(q)/np.maximum(q.sum(0)+q.sum(1),1))
def met(y,p):
    q=cmx(y,p);f=2*np.diag(q)/np.maximum(q.sum(0)+q.sum(1),1);w=(np.subtract.outer(range(6),range(6)))**2
    k=1-(w*q).sum()/((w*np.outer(q.sum(1),q.sum(0))).sum()/q.sum());return (y==p).mean(),f.mean(),(f*q.sum(1)).sum()/len(y),k,abs(y-p).mean()
def fs(p):
    a=[(yo[fo==k]==p[fo==k]).mean() for k in range(1,6)];f=[mf(yo[fo==k],p[fo==k]) for k in range(1,6)];return np.mean(a),np.std(a,ddof=1),np.mean(f),np.std(f,ddof=1)
c=pd.read_csv(W+'classical_oof_same_folds.csv');ct=pd.read_csv(W+'classical_test_all10.csv')
P={k:c[k].values.astype(int)-1 for k in c.columns[3:]};Q={k:ct[k].values.astype(int)-1 for k in ct.columns[2:]}
P.update({m:po[m].argmax(1) for m in M});Q.update({m:pt[m].argmax(1) for m in M})
P['bhb_random_init'],Q['bhb_random_init']=old[0].argmax(1),old[1].argmax(1)
ens={'ENS5 (no MuRIL)':V,'ENS6 (all)':M,'ENS4 (no MuRIL, no BHB)':[m for m in V if m!='banglahatebert']}
ens.update({f'ENS5 minus {m}':[k for k in V if k!=m] for m in V})
for n,s in ens.items():P[n]=np.mean([po[m] for m in s],0).argmax(1);Q[n]=np.mean([pt[m] for m in s],0).argmax(1)
print('model | CV acc sd F1 sd | HO acc F1 wF1 QWK MAE');rows=[]
for k in P:
    r=(*fs(P[k]),*met(yt,Q[k]));rows.append((k,*r));print(k.ljust(32),'%.3f±%.3f %.3f±%.3f | %.4f %.3f %.3f %.3f %.3f'%r)
pd.DataFrame(rows,columns=['model','cv_acc','cv_acc_sd','cv_f1','cv_f1_sd','ho_acc','ho_f1','ho_wf1','ho_qwk','ho_mae']).round(7).to_csv(W+'final_metrics.csv',index=False)
rng=np.random.default_rng(0);It=rng.integers(0,len(yt),(4000,len(yt)));Io=rng.integers(0,len(yo),(1500,len(yo)))
def cmp(a,b):
    o=[]
    for y,D,I in((yo,P,Io),(yt,Q,It)):
        d=[mf(y[i],D[a][i])-mf(y[i],D[b][i]) for i in I];u=((D[a]==y)&(D[b]!=y)).sum();v=((D[a]!=y)&(D[b]==y)).sum()
        o.append('dF1 %+.3f [%+.3f,%+.3f] McN %d/%d p=%.2g'%(mf(y,D[a])-mf(y,D[b]),*np.percentile(d,[2.5,97.5]),u,v,binomtest(int(u),int(u+v)).pvalue))
    print(f'{a} - {b}'.ljust(56),'CV',o[0],'| HO',o[1])
E='ENS5 (no MuRIL)';sc='Linear SVM|combined';sh='Linear SVM|character';l='Logistic Regression|character'
print()
for a,b in [(E,'banglabert'),(E,sc),(E,sh),(E,'ENS6 (all)'),(E,'ENS4 (no MuRIL, no BHB)'),('banglabert',sc),('banglabert',sh),('banglabert',l),('mbert',sc),('mbert',sh),(sc,'xlm_roberta'),(sh,'xlm_roberta'),(sh,'Linear SVM|word'),(l,'Logistic Regression|word'),('banglahatebert','bhb_random_init'),('Linear SVM|word','banglahatebert'),('Complement NB|word' if 'Complement NB|word' in P else list(P)[0],'banglahatebert')]:cmp(a,b)
print('\nCI holdout');
ci={k:np.percentile([mf(yt[i],Q[k][i]) for i in It[:2000]],[2.5,97.5]) for k in Q}
for k in ci:print(k.ljust(32),'[%.3f, %.3f]'%tuple(ci[k]))
pd.DataFrame(ci,index=['lo','hi']).T.to_csv(W+'final_ci.csv')
for k in [sc,'banglabert','banglahatebert',E]:
    q=cmx(yt,Q[k]);print('class F1',k,(2*np.diag(q)/(q.sum(0)+q.sum(1))).round(3),'P',(np.diag(q)/np.maximum(q.sum(0),1)).round(3),'R',(np.diag(q)/q.sum(1)).round(3))
q=cmx(yt,Q[E]);e=q.sum()-np.trace(q);print(q,'errors',e,'within L1-3',q[:3,:3].sum()-np.trace(q[:3,:3]),'within one',round((abs(yt-Q[E])<=1).mean(),4));print((q/q.sum(1,keepdims=True)).round(2))
R=np.array([Q[m]==yt for m in V]);print('error corr',V);print(np.corrcoef(1-R).round(2));n=R.sum(0);er=Q[E]==yt
print('oracle',n.__gt__(0).mean().round(4),[(j,int((n==j).sum()),int(er[n==j].sum())) for j in range(6)])
b=Q['banglabert']==yt;print('fix/break vs BanglaBERT by level',[(j+1,int((er&~b&(yt==j)).sum()),int((~er&b&(yt==j)).sum())) for j in range(6)])
for k in ('Random Forest|reduced','muril'):
    if k in Q:q=cmx(yt,Q[k]);print('recall',k,(np.diag(q)/q.sum(1)).round(3))
L=pd.read_csv(W+'loss.csv').rename(columns={'banglahatebert':'bhb_random_init'});g={}
for k in range(1,6):
    t=open(W+f'bhb_{k}.log').read() if os.path.exists(W+f'bhb_{k}.log') else ''
    g[k]=[float(x) for x in re.findall(r'epoch \d loss ([\d.]+)',t)]
g={k:v for k,v in g.items() if len(v)==5};L['banglahatebert']=np.mean(list(g.values()),0);L.to_csv(W+'final_loss.csv',index=False);print(L.round(3),'bhb folds',list(g))
# confident learning candidates with the final ensemble's OOF probabilities
for lab,p in (('final',np.mean([po[m] for m in V],0)),('original six',np.mean([po[m] if m!='banglahatebert' else old[0] for m in M],0))):
    th=np.array([p[yo==j,j].mean() for j in range(6)]);z=np.where(p>=th,p,-1);s=z.argmax(1);print('CL off-diagonal',lab,int(((z.max(1)>=0)&(s!=yo)).sum()))
