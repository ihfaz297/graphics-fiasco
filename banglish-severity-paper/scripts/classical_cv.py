import os,sys
ROOT=os.environ["BHS_ROOT"].rstrip("/")+"/"
import warnings;warnings.filterwarnings('ignore')
import numpy as np,pandas as pd,time
from sklearn.feature_extraction.text import TfidfVectorizer
from sklearn.decomposition import TruncatedSVD
from sklearn.naive_bayes import ComplementNB
from sklearn.linear_model import LogisticRegression
from sklearn.svm import LinearSVC
from sklearn.ensemble import RandomForestClassifier
from xgboost import XGBClassifier
from lightgbm import LGBMClassifier
from scipy.sparse import hstack
from concurrent.futures import ProcessPoolExecutor
S=ROOT+'z2/BHS/transformer_and_ensemble_models/single_pass_review/'
O=pd.read_csv(S+'oof_predictions.csv',keep_default_na=False);X=O.Text.values;y=O.Level.values;fold=O.fold.values
T=pd.read_csv(S+'test_predictions.csv',keep_default_na=False)
def run(k): # k=1..5 CV fold; k=0 refit on development, predict holdout
    tr=fold!=k; A=X[tr];ya=y[tr];B=X[~tr] if k else T.Text.values
    kw=dict(min_df=2,sublinear_tf=True,dtype=np.float32)
    w=TfidfVectorizer(analyzer='word',ngram_range=(1,2),max_features=100000,**kw);c=TfidfVectorizer(analyzer='char_wb',ngram_range=(3,5),max_features=150000,**kw)
    Aw,Bw,Ac,Bc=w.fit_transform(A),w.transform(B),c.fit_transform(A),c.transform(B)
    F={'word':(Aw,Bw),'character':(Ac,Bc),'combined':(hstack([Aw,Ac]).tocsr(),hstack([Bw,Bc]).tocsr())}
    s=TruncatedSVD(300,n_iter=5,random_state=42);F['reduced']=(s.fit_transform(F['combined'][0]),s.transform(F['combined'][1]))
    LR=lambda:LogisticRegression(max_iter=2000,class_weight='balanced',random_state=42);SV=lambda:LinearSVC(max_iter=5000,class_weight='balanced',random_state=42)
    E={'CNB|word':ComplementNB(),'Logistic Regression|word':LR(),'Logistic Regression|character':LR(),'Logistic Regression|combined':LR(),'Linear SVM|word':SV(),'Linear SVM|character':SV(),'Linear SVM|combined':SV(),
     'Random Forest|reduced':RandomForestClassifier(300,min_samples_leaf=2,class_weight='balanced_subsample',n_jobs=1,random_state=42),
     'XGBoost|reduced':XGBClassifier(n_estimators=300,max_depth=6,learning_rate=.05,subsample=.8,colsample_bytree=.8,tree_method='hist',n_jobs=1,random_state=42),
     'LightGBM|reduced':LGBMClassifier(n_estimators=300,learning_rate=.05,class_weight='balanced',verbosity=-1,n_jobs=1,random_state=42)}
    P={};Q={}
    for n,m in E.items():
        a,b=F[n.split('|')[1]];o=int(n[:3]=='XGB');m.fit(a,ya-o);P[n]=np.asarray(m.predict(b)).astype(int)+o
        if n=='Logistic Regression|character':Q=m.predict_proba(b)
    return k,P,Q
if __name__=='__main__':
    t=time.time();res={};oof={}
    with ProcessPoolExecutor(4) as ex:R=list(ex.map(run,[1,2,3,4,5,0]))
    out=pd.DataFrame({'source_row_id':O.source_row_id,'fold':fold,'y':y});te=pd.DataFrame({'source_row_id':T.source_row_id,'y':T.Level});pr=np.zeros((len(y),6))
    for k,P,Q in R:
        if k==0:np.save(ROOT+'work/lrchar_test.npy',Q)
        else:pr[fold==k]=Q
        for n in P:
            if k==0:te[n]=P[n]
            else:out.loc[fold==k,n]=P[n]
    np.save(ROOT+'work/lrchar_oof.npy',pr);out.to_csv(ROOT+'work/classical_oof_same_folds.csv',index=False);te.to_csv(ROOT+'work/classical_test_all10.csv',index=False);print('sec',time.time()-t)
