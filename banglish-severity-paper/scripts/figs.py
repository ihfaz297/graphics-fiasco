import os
ROOT=os.environ["BHS_ROOT"].rstrip("/")+"/"
import numpy as np,pandas as pd,matplotlib;matplotlib.use('Agg');import matplotlib.pyplot as plt
R=ROOT;S=R+'z2/BHS/transformer_and_ensemble_models/single_pass_review/';F=R+'paper/figures/'
plt.rcParams.update({'font.family':'serif','font.size':8,'axes.spines.top':False,'axes.spines.right':False,'axes.edgecolor':'#888','pdf.fonttype':42})
M=['banglishbert','banglabert','muril','banglahatebert','mbert','xlm_roberta']
N=dict(zip(M,['BanglishBERT','BanglaBERT','MuRIL','BanglaHateBERT†','mBERT','XLM-R']))
c=pd.read_csv(R+'work/classical_test_preds.csv');y=c.y.values-1
pr={m:np.load(S+f'test_probabilities_{m}.npy') for m in M};P={m:p.argmax(1) for m,p in pr.items()};P['ens']=np.mean(list(pr.values()),0).argmax(1)
for k in c.columns[2:]:P[k]=c[k].values-1
def mf(y,p):
    q=np.bincount(y*6+p,minlength=36).reshape(6,6);return np.mean(2*np.diag(q)/np.maximum(q.sum(0)+q.sum(1),1))
I=np.random.default_rng(0).integers(0,len(y),(2000,len(y)))
T=pd.read_csv(R+'z2/BHS/CLassic_Models_Tables_and_Figures_Moni/all_experiment_csv_files/classical_model_test_performance.csv')
val={f'{a}|{b}':v for a,b,v in zip(T.model,T.feature_type,T.macro_f1)}
rows=[('Soft-voting ensemble','ens','e')]+[(N[m],m,'t') for m in M]+[(f"{a.replace('Logistic Regression','LR').replace('Linear SVM','SVM')} ({b[:4] if b!='reduced' else 'SVD'})",f'{a}|{b}','c') for a,b in zip(T.model,T.feature_type)]
rows=[(n,k,g,val.get(k) or mf(y,P[k]),np.percentile([mf(y[i],P[k][i]) for i in I],[2.5,97.5]) if k in P else None) for n,k,g in rows];rows.sort(key=lambda r:r[3])
col={'e':'#00b894','t':'#257de0','c':'#f47230'};lab={'e':'Ensemble','t':'Transformer','c':'TF-IDF classical'}
fig,ax=plt.subplots(figsize=(3.45,3.5))
for i,(n,k,g,v,ci) in enumerate(rows):
    ax.barh(i,v,color=col[g],height=.66)
    if ci is not None:ax.plot(ci,[i,i],color='#222',lw=.9)
    ax.text((ci[1] if ci is not None else v)+.012,i,f'{v:.3f}',va='center',fontsize=7,color='#222')
ax.set_yticks(range(len(rows)),[r[0] for r in rows]);ax.set_xlim(0,.8);ax.set_xlabel('Holdout macro-F1');ax.tick_params(length=0)
ax.legend([plt.Rectangle((0,0),1,1,color=col[g]) for g in 'etc'],[lab[g] for g in 'etc'],frameon=False,fontsize=7,loc='lower center',bbox_to_anchor=(.35,1.0),ncol=3,columnspacing=1,handlelength=1.2)
fig.tight_layout(pad=.3);fig.savefig(F+'fig1_macro_f1.pdf');fig.savefig(F+'fig1_macro_f1.png',dpi=200)
L=pd.read_csv(R+'work/loss.csv');fig,ax=plt.subplots(figsize=(3.45,2.35));x=np.arange(1,6)
ax.axhline(.598,color='#888',lw=.9,ls='--');ax.text(4.0,.612,'constant predictor (0.598)',fontsize=7,color='#444')
off={'mbert':-.004,'banglishbert':-.026,'banglabert':.016,'banglahatebert':.012,'xlm_roberta':-.012}
for m in L.columns:
    h={'muril':'#f47230','banglahatebert':'#257de0'}.get(m,'#9a9a96');ax.plot(x,L[m],color=h,lw=2 if h!='#9a9a96' else 1.2,marker='o',ms=3.5)
    ax.text(5.1,L[m].iloc[-1]+off.get(m,0),N[m],va='center',fontsize=7,color='#222')
ax.set_xlim(.9,6.7);ax.set_ylim(.1,.7);ax.set_xticks(x);ax.set_xlabel('Epoch');ax.set_ylabel('Mean training loss');fig.tight_layout(pad=.3);fig.savefig(F+'fig2_training_loss.pdf');fig.savefig(F+'fig2_training_loss.png',dpi=200)
q=np.bincount(y*6+P['ens'],minlength=36).reshape(6,6);r=q/q.sum(1,keepdims=True);fig,ax=plt.subplots(figsize=(3.3,2.75));ax.imshow(r,cmap='Blues',vmin=0,vmax=1)
for i in range(6):
    for j in range(6):ax.text(j,i,f'{q[i,j]}\n{100*r[i,j]:.0f}%',ha='center',va='center',fontsize=6.3,color='white' if r[i,j]>.55 else '#222')
ax.set_xticks(range(6),range(1,7));ax.set_yticks(range(6),range(1,7));ax.set_xlabel('Predicted level');ax.set_ylabel('True level');ax.tick_params(length=0)
for s in ax.spines.values():s.set_visible(False)
fig.tight_layout(pad=.3);fig.savefig(F+'fig3_ensemble_confusion.pdf');fig.savefig(F+'fig3_ensemble_confusion.png',dpi=200)
