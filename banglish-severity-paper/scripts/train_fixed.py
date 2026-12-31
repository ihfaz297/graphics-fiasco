"""Retrain one encoder with the notebook's settings (weighted CORN, AdamW 2e-5, 5 epochs, bs 16, same folds/seeds), float32.
usage: train_fixed.py {bhb|muril} fold(1-5, 0=refit+holdout) [max_steps]"""
import os,sys,time,random
ROOT=os.environ["BHS_ROOT"].rstrip("/")+"/"
import numpy as np,pandas as pd,torch,torch.nn.functional as F
from transformers import AutoTokenizer,BertConfig,BertForSequenceClassification,get_linear_schedule_with_warmup
key,fold=sys.argv[1],int(sys.argv[2]);mx=int(sys.argv[3]) if len(sys.argv)>3 else None
torch.set_num_threads(int(os.environ.get('NT','4')))
ID={'bhb':'saroarj/BanglaHateBert','muril':'google/muril-base-cased'}[key]
S=ROOT+'z2/BHS/transformer_and_ensemble_models/single_pass_review/'
O=pd.read_csv(S+'oof_predictions.csv',keep_default_na=False);T=pd.read_csv(S+'test_predictions.csv',keep_default_na=False)
X=O.Text.tolist();y=O.Level.values-1;f=O.fold.values
tr=np.flatnonzero(f!=fold);ev=np.flatnonzero(f==fold)
Xt=[X[i] for i in tr];yt=y[tr];Xe=[X[i] for i in ev] if fold else T.Text.tolist();ye=y[ev] if fold else T.Level.values-1
seed=42+(fold or 10000);random.seed(seed);np.random.seed(seed);torch.manual_seed(seed)
tok=AutoTokenizer.from_pretrained(ID)
cfg=BertConfig.from_pretrained(ID);cfg.num_labels=5
model,info=BertForSequenceClassification.from_pretrained(ID,config=cfg,ignore_mismatched_sizes=True,output_loading_info=True)
print('MISSING',sorted(info['missing_keys']),'MISMATCHED',[str(m)[:60] for m in info['mismatched_keys']],'UNEXPECTED n',len(info['unexpected_keys']),'tok',len(tok),'emb',model.get_input_embeddings().weight.shape,flush=True)
c=np.bincount(yt,minlength=6);w=torch.tensor(np.minimum(np.sqrt(len(yt)/(6*c)),3)*np.array([1.5,1.5,1,1,1,1]),dtype=torch.float32)
def corn(l,y):
    L=[]
    for t in range(5):
        e=y>=t
        if e.any():
            b=F.binary_cross_entropy_with_logits(l[e,t],(y[e]>t).float(),reduction='none');s=w[y[e]];L.append((b*s).sum()/s.sum())
    return sum(L)/len(L)
nd=('bias','LayerNorm.weight');P=list(model.named_parameters())
opt=torch.optim.AdamW([{'params':[p for n,p in P if not any(k in n for k in nd)],'weight_decay':.01},{'params':[p for n,p in P if any(k in n for k in nd)],'weight_decay':0.}],lr=2e-5)
n=int(np.ceil(len(yt)/16));sch=get_linear_schedule_with_warmup(opt,int(.1*n*5),n*5)
E=[tok(t,truncation=True,max_length=128)['input_ids'] for t in Xt];Ee=[tok(t,truncation=True,max_length=128)['input_ids'] for t in Xe]
AC=lambda:torch.autocast('cpu',dtype=torch.bfloat16,enabled=os.environ.get('BF16')=='1')
def batch(E,ix):
    m=max(len(E[i]) for i in ix);a=torch.full((len(ix),m),tok.pad_token_id or 0);k=torch.zeros((len(ix),m),dtype=torch.long)
    for r,i in enumerate(ix):a[r,:len(E[i])]=torch.tensor(E[i]);k[r,:len(E[i])]=1
    return dict(input_ids=a,attention_mask=k)
g=torch.Generator();g.manual_seed(seed);yy=torch.tensor(yt);t0=time.time();st=0
for ep in range(5):
    model.train();pm=torch.randperm(len(yt),generator=g).tolist();tot=0
    for b in range(0,len(pm),16):
        ix=pm[b:b+16];
        with AC():lg=model(**batch(E,ix)).logits
        loss=corn(lg.float(),yy[ix]);opt.zero_grad();loss.backward();torch.nn.utils.clip_grad_norm_(model.parameters(),1.);opt.step();sch.step();tot+=loss.item();st+=1
        if mx and st>=mx:print('sec/step',(time.time()-t0)/st,'steps per epoch',n);sys.exit()
    print(f'{key} fold {fold} epoch {ep+1} loss {tot/n:.4f} t={time.time()-t0:.0f}s',flush=True)
model.eval();o=[]
with torch.no_grad():
    for b in range(0,len(Ee),64):o.append(torch.sigmoid(model(**batch(Ee,list(range(b,min(b+64,len(Ee)))))).logits).numpy())
q=np.cumprod(np.concatenate(o).astype(float),1);p=np.c_[1-q[:,0],q[:,:-1]-q[:,1:],q[:,-1]];np.save(ROOT+f'work/{key}_fixed_{fold}.npy',p.astype('float32'))
d=p.argmax(1);m=np.bincount(ye*6+d,minlength=36).reshape(6,6);print(f'RESULT {key} fold {fold} acc {(d==ye).mean():.4f} macroF1 {np.mean(2*np.diag(m)/np.maximum(m.sum(0)+m.sum(1),1)):.4f}',flush=True)
