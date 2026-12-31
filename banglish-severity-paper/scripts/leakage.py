"""Exact and near-duplicate overlap between development and holdout text, and scores without those rows. Run after final.py."""
import os,re
R=os.environ["BHS_ROOT"].rstrip("/")+"/"
import numpy as np,pandas as pd
from sklearn.feature_extraction.text import TfidfVectorizer
from sklearn.metrics import f1_score
S=R+'z2/BHS/transformer_and_ensemble_models/single_pass_review/';W=R+'work/'
O=pd.read_csv(S+'oof_predictions.csv',keep_default_na=False);T=pd.read_csv(S+'test_predictions.csv',keep_default_na=False)
n=lambda s:re.sub(r'[^a-z0-9]+',' ',s.lower()).strip()
a,b=O.Text.map(n),T.Text.map(n);print('exact overlap',T.Text.isin(set(O.Text)).sum())
v=TfidfVectorizer(analyzer='char_wb',ngram_range=(3,5)).fit(a);s=(v.transform(b)@v.transform(a).T).max(1).toarray().ravel()
y=T.Level.values-1;P=[np.load(W+'banglahatebert_fixed_test.npy')]+[np.load(S+f'test_probabilities_{m}.npy') for m in('banglishbert','banglabert','mbert','xlm_roberta')]
Q={'ensemble':np.mean(P,0).argmax(1),'banglabert':P[2].argmax(1),'svm_combined':pd.read_csv(W+'classical_test_all10.csv')['Linear SVM|combined'].values-1}
for t in(9,.9,.8):
    k=s<t;print('all rows' if t==9 else f'without cosine >= {t}','n',k.sum(),{m:'acc %.4f F1 %.4f'%((p[k]==y[k]).mean(),f1_score(y[k],p[k],average='macro')) for m,p in Q.items()})
