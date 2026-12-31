import os
ROOT=os.environ["BHS_ROOT"].rstrip("/")+"/"
import numpy as np,pandas as pd,itertools
from sklearn.metrics import f1_score,accuracy_score,cohen_kappa_score,mean_absolute_error
S=ROOT+'z2/BHS/transformer_and_ensemble_models/single_pass_review/'
M=['banglishbert','banglabert','muril','banglahatebert','mbert','xlm_roberta']
T=pd.read_csv(S+'test_predictions.csv',keep_default_na=False);O=pd.read_csv(S+'oof_predictions.csv',keep_default_na=False)
yt=T.Level.values-1;yo=O.Level.values-1
pt={m:np.load(S+f'test_probabilities_{m}.npy') for m in M};po={m:np.load(S+f'oof_probabilities_{m}.npy') for m in M}
f=lambda y,p:f1_score(y,p,average='macro',zero_division=0)
def ev(ms,d,y):
    p=np.mean([d[m] for m in ms],0).argmax(1);return f(y,p),accuracy_score(y,p),cohen_kappa_score(y,p,weights='quadratic'),abs(y-p).mean()
def line(n,ms):print(n.ljust(34),'OOF %.4f %.4f %.4f %.4f'%ev(ms,po,yo),'| TEST %.4f %.4f %.4f %.4f'%ev(ms,pt,yt))
print('F1 acc qwk mae')
for m in M:line(m,[m])
line('all6',M)
for m in M:line('minus '+m,[x for x in M if x!=m])
V=[m for m in M if m not in('muril','banglahatebert')];line('valid4',V);line('two best',['banglishbert','banglabert'])
print('MuRIL test prob rows unique:',np.unique(pt['muril'].round(6),axis=0))
for k in range(5):
    q=O.fold.values==k+1;print('muril fold',k+1,'pred dist',np.bincount(po['muril'][q].argmax(1),minlength=6),'prob std',po['muril'][q].std(0).round(4),'F1 %.3f'%f(yo[q],po['muril'][q].argmax(1)))
print('mean max prob',{m:round(float(pt[m].max(1).mean()),3) for m in M})
def ece(p,y):
    c=p.max(1);a=p.argmax(1)==y;b=np.minimum((c*10).astype(int),9);return sum(abs(c[b==i].mean()-a[b==i].mean())*(b==i).mean() for i in range(10) if (b==i).any())
E=np.mean([pt[m] for m in M],0);print('ECE',{**{m:round(ece(pt[m],yt),3) for m in M},'ens':round(ece(E,yt),3)})
W={m:pt[m].argmax(1)!=yt for m in M}
print('error corr test');print(pd.DataFrame({m:W[m].astype(int) for m in M if m!='muril'}).corr().round(2))
right=np.sum([~W[m] for m in M if m!='muril'],0);print('n of 5 correct:',np.bincount(right),'oracle5',(right>0).mean(),'all-wrong',(right==0).mean())
ew=E.argmax(1)!=yt
print('ens correct by n correct',[ (k,int((~ew[right==k]).sum()),int((right==k).sum())) for k in range(6)])
bb=W['banglabert'];print('vs banglabert fixed',int((bb&~ew).sum()),'broken',int((~bb&ew).sum()))
print('fixed/broken by class',[(c+1,int((bb&~ew&(yt==c)).sum()),int((~bb&ew&(yt==c)).sum())) for c in range(6)])
# prior loss for constant predictor, class-weighted CORN on dev
c=np.bincount(yo,minlength=6);w=np.sqrt(len(yo)/(6*c))*np.array([1.5,1.5,1,1,1,1]);L=[]; cond=[]
for t in range(5):
    e=np.arange(6)>=t;p=(w*c)[np.arange(6)>t].sum()/(w*c)[e].sum();cond.append(p);L.append(-(p*np.log(p)+(1-p)*np.log(1-p)))
g=np.cumprod(cond);print('constant-predictor CORN loss %.4f'%np.mean(L),'its level probs',np.r_[1-g[0],g[:-1]-g[1:],g[-1]].round(4))
d=pd.read_csv(S+'fold_assignments.csv',keep_default_na=False)
g=d.groupby('Text');print('dup texts',int((g.size()>1).sum()),'rows',int(d.Text.duplicated(keep=False).sum()),'conflicting-label texts',int((g.Level.nunique()>1).sum()))
dv=d[d.partition=='development'];ho=d[d.partition!='development'];ov=set(dv.Text)&set(ho.Text);print('dev/test overlap',len(ov),'test rows',int(ho.Text.isin(ov).sum()))
norm=d.Text.str.lower().str.replace(r'[^a-z0-9]','',regex=True);print('near-dup after normalisation: unique',norm.nunique(),'test rows whose norm in dev',int(norm[ho.index].isin(set(norm[dv.index])).sum()))
import re
print('Bangla script rows',int(d.Text.str.contains('[\u0980-\u09ff]').sum()),'nonascii',int(d.Text.str.contains(r'[^\x00-\x7f]').sum()),'upper',int(d.Text.str.contains('[A-Z]').sum()))
n=d.Text.str.split().str.len();print('words',n.describe().round(1).to_dict());print(n.groupby(d.Level).median().to_dict())
tok=dv.Text.str.lower().str.findall(r'\b\w\w+\b');from collections import Counter
C=Counter(t for r in tok for t in r);print('dev types',len(C),'hapax',sum(v==1 for v in C.values())/len(C))
tt=[t for r in ho.Text.str.lower().str.findall(r'\b\w\w+\b') for t in r];print('test token OOV (not in dev) %.3f  (<2 dev count) %.3f types %.3f'%(np.mean([t not in C for t in tt]),np.mean([C[t]<2 for t in tt]),np.mean([t not in C for t in set(tt)])))
cg=lambda s:[(' '+w+' ')[i:i+k] for w in s.lower().split() for k in(3,4,5) for i in range(max(1,len(w)+3-k))]
G=set(x for s in dv.Text for x in set(cg(s)));print('test char-ngram OOV %.3f'%np.mean([x not in G for s in ho.Text for x in cg(s)]))
for root in ['maira','mere','kutt','jobai','fashi']:
    print(root,Counter(t for t in C.elements() if t.startswith(root[:4])).most_common(9))
