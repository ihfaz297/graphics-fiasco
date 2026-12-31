import os
ROOT=os.environ["BHS_ROOT"].rstrip("/")+"/"
import numpy as np,pandas as pd,itertools
from scipy.stats import binomtest
S=ROOT+'z2/BHS/transformer_and_ensemble_models/single_pass_review/'
M=['banglishbert','banglabert','muril','banglahatebert','mbert','xlm_roberta']
O=pd.read_csv(S+'oof_predictions.csv',keep_default_na=False);T=pd.read_csv(S+'test_predictions.csv',keep_default_na=False)
yo=O.Level.values-1;yt=T.Level.values-1;fo=O.fold.values
po={m:np.load(S+f'oof_probabilities_{m}.npy') for m in M};pt={m:np.load(S+f'test_probabilities_{m}.npy') for m in M}
po['LRchar']=np.load(ROOT+'work/lrchar_oof.npy');pt['LRchar']=np.load(ROOT+'work/lrchar_test.npy')
def mf(y,p):
    q=np.bincount(y*6+p,minlength=36).reshape(6,6);return np.mean(2*np.diag(q)/np.maximum(q.sum(0)+q.sum(1),1))
def fs(p):
    f=[mf(yo[fo==k],p[fo==k]) for k in range(1,6)];a=[(yo[fo==k]==p[fo==k]).mean() for k in range(1,6)];return np.mean(a),np.std(a,ddof=1),np.mean(f),np.std(f,ddof=1)
c=pd.read_csv(ROOT+'work/classical_oof_same_folds.csv');ct=pd.read_csv(ROOT+'work/classical_test_all10.csv')
P={k:c[k].values.astype(int)-1 for k in c.columns[3:]};P.update({m:po[m].argmax(1) for m in M});Q={k:ct[k].values-1 for k in ct.columns[2:]};Q.update({m:pt[m].argmax(1) for m in M})
print('SAME-FOLD CV: acc±sd F1±sd | holdout acc F1')
for k in P:print(k.ljust(30),'%.3f±%.3f %.3f±%.3f | %.3f %.3f'%(*fs(P[k]),(Q[k]==yt).mean(),mf(yt,Q[k])))
R=[]
for r in range(1,8):
    for s in itertools.combinations(list(po),r):
        a=np.mean([po[m] for m in s],0).argmax(1);b=np.mean([pt[m] for m in s],0).argmax(1);R.append(('+'.join(s),r,*fs(a),(b==yt).mean(),mf(yt,b)))
R=pd.DataFrame(R,columns=['members','n','cv_acc','cv_acc_sd','cv_f1','cv_f1_sd','ho_acc','ho_f1']).round(4);R.to_csv(ROOT+'work/all_combinations.csv',index=False)
pd.set_option('display.width',200,'display.max_colwidth',80)
t=R[~R.members.str.contains('LRchar')]
print('TOP transformer-only by CV F1');print(t.sort_values('cv_f1',ascending=False).head(8).to_string());print('PAIRS');print(t[t.n==2].sort_values('cv_f1',ascending=False).to_string());print('TOP with LR');print(R[R.members.str.contains('LRchar')].sort_values('cv_f1',ascending=False).head(6).to_string())
print(R[R.members.isin(['+'.join(M),'banglishbert+banglabert+mbert+xlm_roberta','banglishbert+banglabert+mbert'])].to_string())
sets={'all6':M,'valid4':['banglishbert','banglabert','mbert','xlm_roberta'],'three':['banglishbert','banglabert','mbert'],'valid4+LR':['banglishbert','banglabert','mbert','xlm_roberta','LRchar'],'BB+MuRIL':['banglishbert','muril']}
for n,s in sets.items():P[n]=np.mean([po[m] for m in s],0).argmax(1);Q[n]=np.mean([pt[m] for m in s],0).argmax(1)
rng=np.random.default_rng(0)
def cmp(a,b):
    o=[]
    for y,D in((yo,P),(yt,Q)):
        I=rng.integers(0,len(y),(1500,len(y)));d=[mf(y[i],D[a][i])-mf(y[i],D[b][i]) for i in I];u=((D[a]==y)&(D[b]!=y)).sum();v=((D[a]!=y)&(D[b]==y)).sum()
        o.append('dF1 %+.4f [%+.3f,%+.3f] McN %d/%d p=%.3g'%(mf(y,D[a])-mf(y,D[b]),*np.percentile(d,[2.5,97.5]),u,v,binomtest(int(u),int(u+v)).pvalue))
    print(f'{a} - {b}'.ljust(42),'CV',o[0],'| HO',o[1])
for a,b in [('valid4','all6'),('valid4','banglabert'),('three','valid4'),('valid4+LR','valid4'),('BB+MuRIL','banglishbert'),('banglabert','Linear SVM|character'),('banglabert','Linear SVM|combined'),('mbert','Linear SVM|character'),('Linear SVM|character','xlm_roberta'),('Linear SVM|combined','xlm_roberta')]:cmp(a,b)
