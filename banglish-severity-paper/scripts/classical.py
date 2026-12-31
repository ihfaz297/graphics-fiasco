import os
ROOT=os.environ["BHS_ROOT"].rstrip("/")+"/"
import sys,json,numpy as np,pandas as pd,warnings;warnings.filterwarnings('ignore')
from concurrent.futures import ProcessPoolExecutor
from sklearn.model_selection import train_test_split
from sklearn.feature_extraction.text import TfidfVectorizer
from sklearn.pipeline import Pipeline,FeatureUnion
from sklearn.decomposition import TruncatedSVD
from sklearn.naive_bayes import ComplementNB
from sklearn.linear_model import LogisticRegression
from sklearn.svm import LinearSVC
from sklearn.ensemble import RandomForestClassifier
from sklearn.metrics import f1_score,accuracy_score
R=ROOT; B=R+'z2/BHS/'
df=pd.read_csv(B+'transformer_and_ensemble_models/single_pass_review/fold_assignments.csv',keep_default_na=False)
idx=np.arange(len(df)); dev,te=train_test_split(idx,test_size=.2,random_state=42,stratify=df.Level)
W=dict(analyzer='word',ngram_range=(1,2),min_df=2,max_features=100000,sublinear_tf=True,dtype=np.float32)
C=dict(analyzer='char_wb',ngram_range=(3,5),min_df=2,max_features=150000,sublinear_tf=True,dtype=np.float32)
def feat(k):
    if k=='word':return TfidfVectorizer(**W)
    if k=='character':return TfidfVectorizer(**C)
    return FeatureUnion([('w',TfidfVectorizer(**W)),('c',TfidfVectorizer(**C))])
def clf(m):
    if m=='CNB':return ComplementNB()
    if m=='Logistic Regression':return LogisticRegression(max_iter=2000,class_weight='balanced',random_state=42)
    if m=='Linear SVM':return LinearSVC(max_iter=5000,class_weight='balanced',random_state=42)
    if m=='Random Forest':return RandomForestClassifier(300,max_features='sqrt',min_samples_leaf=2,class_weight='balanced_subsample',n_jobs=1,random_state=42)
E=[('CNB','word'),('Logistic Regression','word'),('Logistic Regression','character'),('Logistic Regression','combined'),('Linear SVM','word'),('Linear SVM','character'),('Linear SVM','combined'),('Random Forest','reduced')]
def run(e):
    m,k=e; s=[('f',feat(k))]
    if k=='reduced': s.append(('svd',TruncatedSVD(300,n_iter=5,random_state=42)))
    p=Pipeline(s+[('c',clf(m))])
    # match notebook row order: train then val concatenated
    tr,va=train_test_split(dev,test_size=.125,random_state=42,stratify=df.Level.values[dev]); o=np.r_[tr,va]
    p.fit(df.Text.values[o],df.Level.values[o]); return e,p.predict(df.Text.values[te])
if __name__=='__main__':
    ref=pd.read_csv(B+'CLassic_Models_Tables_and_Figures_Moni/all_experiment_csv_files/classical_model_test_performance.csv').set_index(['model','feature_type'])
    tid=pd.read_csv(B+'transformer_and_ensemble_models/single_pass_review/test_predictions.csv').source_row_id.values
    print('same test rows+order as transformers:',np.array_equal(df.source_row_id.values[te],tid))
    y=df.Level.values[te]; out={'source_row_id':tid,'y':y}
    with ProcessPoolExecutor(4) as ex:
        for e,p in ex.map(run,E):
            out[e[0]+'|'+e[1]]=p; r=ref.loc[e]
            print(e,'rerun F1 %.4f acc %.4f | reported %.4f %.4f'%(f1_score(y,p,average='macro'),accuracy_score(y,p),r.macro_f1,r.accuracy))
    pd.DataFrame(out).to_csv(R+'work/classical_test_preds.csv',index=False)
