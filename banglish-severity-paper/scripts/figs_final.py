"""Figures for the final paper, from the outputs of final.py."""
import os
R=os.environ["BHS_ROOT"].rstrip("/")+"/"
import numpy as np,pandas as pd,matplotlib;matplotlib.use('Agg');import matplotlib.pyplot as plt
W=R+'work/';F=R+'paper/figures/';S=R+'z2/BHS/transformer_and_ensemble_models/single_pass_review/'
plt.rcParams.update({'font.family':'serif','font.size':8,'axes.spines.top':False,'axes.spines.right':False,'axes.edgecolor':'#888','pdf.fonttype':42})
D=pd.read_csv(W+'final_metrics.csv').set_index('model');C=pd.read_csv(W+'final_ci.csv',index_col=0);E='ENS5 (no MuRIL)'
N={'banglishbert':'BanglishBERT','banglabert':'BanglaBERT','muril':'MuRIL','banglahatebert':'BanglaHateBERT','mbert':'mBERT','xlm_roberta':'XLM-R'}
rows=[('Soft-voting ensemble',E,'e')]+[(v,k,'t') for k,v in N.items()]+[('Random init.†','bhb_random_init','r')]
for k in D.index:
    if '|' in k:
        a,b=k.split('|');rows.append((f"{a.replace('Logistic Regression','LR').replace('Linear SVM','SVM')} ({'SVD' if b=='reduced' else b[:4]})",k,'c'))
rows.sort(key=lambda r:D.ho_f1[r[1]]);assert len(rows)==18
col={'e':'#00b894','t':'#257de0','c':'#f47230','r':'#9a9a96'};lab={'e':'Ensemble','t':'Transformer','c':'TF-IDF classical'}
fig,ax=plt.subplots(figsize=(3.45,3.6))
for i,(n,k,g) in enumerate(rows):
    lo,hi=C.loc[k];ax.barh(i,D.ho_f1[k],color=col[g],height=.66);ax.plot([lo,hi],[i,i],color='#222',lw=.9);ax.text(hi+.012,i,f'{D.ho_f1[k]:.3f}',va='center',fontsize=7,color='#222')
ax.set_yticks(range(len(rows)),[r[0] for r in rows]);ax.set_xlim(0,.8);ax.set_xlabel('Holdout macro-F1');ax.tick_params(length=0)
ax.legend([plt.Rectangle((0,0),1,1,color=col[g]) for g in 'etc'],[lab[g] for g in 'etc'],frameon=False,fontsize=7,loc='lower center',bbox_to_anchor=(.35,1.0),ncol=3,columnspacing=1,handlelength=1.2)
fig.tight_layout(pad=.3);[fig.savefig(F+'fig1_macro_f1.'+e,dpi=200) for e in('pdf','png')]
L=pd.read_csv(W+'final_loss.csv').drop(columns='bhb_random_init');fig,ax=plt.subplots(figsize=(3.45,2.35));x=np.arange(1,6)
ax.axhline(.598,color='#888',lw=.9,ls='--');ax.text(4.0,.612,'constant predictor (0.598)',fontsize=7,color='#444')
off={'mbert':-.004,'banglishbert':-.026,'banglabert':.016,'banglahatebert':.014,'xlm_roberta':-.014}
for m in L.columns:
    h={'muril':'#f47230','banglahatebert':'#257de0'}.get(m,'#9a9a96');ax.plot(x,L[m],color=h,lw=2 if h!='#9a9a96' else 1.2,marker='o',ms=3.5);ax.text(5.1,L[m].iloc[-1]+off.get(m,0),N[m],va='center',fontsize=7,color='#222')
ax.set_xlim(.9,6.7);ax.set_ylim(.1,.7);ax.set_xticks(x);ax.set_xlabel('Epoch');ax.set_ylabel('Mean training loss');fig.tight_layout(pad=.3);[fig.savefig(F+'fig2_training_loss.'+e,dpi=200) for e in('pdf','png')]
y=pd.read_csv(S+'test_predictions.csv',keep_default_na=False).Level.values-1
p=np.mean([np.load(W+'banglahatebert_fixed_test.npy') if m=='banglahatebert' else np.load(S+f'test_probabilities_{m}.npy') for m in N if m!='muril'],0).argmax(1)
q=np.bincount(y*6+p,minlength=36).reshape(6,6);r=q/q.sum(1,keepdims=True);fig,ax=plt.subplots(figsize=(3.3,2.75));ax.imshow(r,cmap='Blues',vmin=0,vmax=1)
for i in range(6):
    for j in range(6):ax.text(j,i,f'{q[i,j]}\n{100*r[i,j]:.0f}%',ha='center',va='center',fontsize=6.3,color='white' if r[i,j]>.55 else '#222')
ax.set_xticks(range(6),range(1,7));ax.set_yticks(range(6),range(1,7));ax.set_xlabel('Predicted level');ax.set_ylabel('True level');ax.tick_params(length=0)
for s in ax.spines.values():s.set_visible(False)
fig.tight_layout(pad=.3);[fig.savefig(F+'fig3_ensemble_confusion.'+e,dpi=200) for e in('pdf','png')]
