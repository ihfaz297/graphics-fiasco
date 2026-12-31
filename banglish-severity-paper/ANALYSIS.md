# Analysis and inconsistency report

Covers the two result sets (classical notebook `banglish.ipynb`, transformer notebook `bhs3.ipynb`) behind `main.pdf`. All numbers are holdout macro-F1 (n = 1,607) unless stated.

## Must be settled before submission

1. **BanglaHateBERT's pre-trained weights were never loaded.** The notebook log says `Loading weights: 0it`. Every `bert.*` parameter is UNEXPECTED and every `electra.*` parameter is MISSING, because the checkpoint holds BERT weights but was opened as an ELECTRA model. The 0.527 score belongs to a randomly initialized network. It cannot support a claim such as "BanglaHateBERT is weak on Banglish". The paper marks the row with a dagger and says this openly.
   Fix: load it with the BERT class. Tested: every encoder weight then loads and only the 6-level output layer is new:
   ```python
   from transformers import BertConfig, BertForSequenceClassification
   cfg = BertConfig.from_pretrained("saroarj/BanglaHateBert", num_labels=5)
   model = BertForSequenceClassification.from_pretrained(
       "saroarj/BanglaHateBert", config=cfg, ignore_mismatched_sizes=True)
   ```
   A rerun changes that row, the ensemble row, and every table and figure that uses them.
2. **MuRIL collapsed in training.** It predicts Level 3 for all 1,607 holdout comments with practically identical probabilities (QWK = 0). This is a failed run, not evidence about MuRIL's language ability. The logs do not show which setting caused it.
3. **Dataset facts are missing.** Nothing in the files states how many comments come from BanTH and how many from Mendeley, who assigned the severity labels, the guideline, or the inter-annotator agreement. The red placeholder in Section III-A needs this, as do the author fields. That the data comes from these two sources is taken from the message, not verified against the files.

## Update: classical models rerun on the transformers' CV folds

`results/same_fold_cv_and_combinations_output.txt` has accuracy and macro-F1 for every model on identical folds, plus all ensemble combinations. A corrected BanglaHateBERT run is in progress; `main.pdf` does not include these updates yet.

## Why the results look the way they do

**Classical models.** The good ones are the linear models with character n-grams (0.625-0.635). They are not better than the transformers overall:

| Comparison | Difference in macro-F1 | McNemar p (accuracy) |
|---|---|---|
| BanglaBERT vs SVM (combined) | +0.022, CI [-0.007, 0.052] | 0.59, no difference shown |
| mBERT vs SVM (combined) | +0.001 | 0.39, no difference shown |
| BanglaBERT vs LR (character) | +0.020, CI [-0.007, 0.047] | 0.006, BanglaBERT more accurate |
| SVM (combined) vs XLM-R | +0.029 | 0.014, SVM more accurate |

- Spelling variation: 15.9% of holdout word tokens are unseen in development, against 4.2% of character n-grams.
- Levels 4-6 carry strong keywords, and the median comment is 6 words long.
- Tree models are weak. They see 300 SVD components and lean to Level 3 (random forest: 97% recall on Level 3, 4% on Level 1).

**Ensemble (0.686).** Significantly better than BanglaBERT (p < 0.001).
- Errors of the five working members correlate at only 0.45-0.53. At least one is right on 88.9% of comments.
- It fixes 136 BanglaBERT errors and adds 65. The net +71 is all from Level 3; Levels 2, 4 and 6 lose slightly.
- Removing MuRIL or BanglaHateBERT barely changes it. The work is done by BanglaBERT, BanglishBERT and mBERT.

**MuRIL.** Its training loss stays near 0.598, the value for a predictor that ignores its input. "It does not know Roman script" is the wrong explanation: MuRIL was pre-trained on transliterated text too.

## Other inconsistencies and ambiguities

| # | Issue | Handling in the paper |
|---|---|---|
| 4 | CV is not comparable across families: classical uses 5,621 rows with StratifiedKFold, transformers use 6,425 rows with StratifiedGroupKFold | Families compared on the holdout only |
| 5 | The best classical model depends on the criterion: SVM-char (CV), LR-char (validation and holdout macro-F1), SVM-combined (holdout accuracy, QWK, MAE) | All reported; no single winner claimed |
| 6 | 8,032 rows but 8,005 unique texts. `drop_exact_duplicates=True` is set but nothing is dropped. Six texts are in both development and holdout | Stated |
| 7 | Two texts carry conflicting labels: rows 150/7251 (Level 3 vs 1) and 5504/7998 (Level 3 vs 6) | Not changed |
| 8 | The file is named `Final_Balanced_Dataset`, but Level 3 is 48.2% and Level 6 is 7.0% | Described as imbalanced |
| 9 | Config says `loss_type: weighted_ce`; the code actually trains class-weighted CORN (ordinal) | Described as CORN |
| 10 | Class weighting differs: "balanced" (LR, SVM, RF, LightGBM), none (CNB, XGBoost), square-root with a 1.5 boost for Levels 1-2 (transformers) | Stated |
| 11 | `bhs3.ipynb` output stops during BanglaBERT's final refit, so there are no logs for the final MuRIL, BanglaHateBERT, mBERT and XLM-R refits. For BanglaHateBERT, the loading failure is seen in the CV logs; the refit calls the same function | Diagnosis rests on CV logs and saved probabilities |
| 12 | Classical holdout predictions were not saved, only scores. Rerun here: CNB and all SVMs match exactly; LR differs by up to 0.002 and random forest by 0.007 (0.446 vs 0.440). XGBoost and LightGBM were not rerun | Tables use the original scores; tests use the rerun |
| 13 | MuRIL's CV macro-F1 is 0.200 as a fold mean and 0.234 pooled | Fold mean reported |
| 14 | Confident learning flags 1,062 development rows (16.5%) as possible label errors; the review sheet is empty | Reported as unverified |
| 15 | Classical figures jump from Figure 2 to Figure 4 | New figures made |

**In the reference papers**
- Tanvir et al., reference [14] ("BanglaLLM", arXiv 2404.12345) points to an unrelated physics paper. Do not copy that citation.
- Tanvir et al. say high-severity classes exceed 0.90 precision, but their table gives 0.87 for Violence.

## Files

- `main.tex`, `main.pdf`, `figures/`: the paper (IEEE conference format, 5 pages). Upload `main.tex` and `figures/` to Overleaf to edit.
- `scripts/`: analysis code. Set `BHS_ROOT` to a folder containing `z2/BHS/` (the unzipped second archive) and a `work/` folder; run `classical.py` first.
- `results/`: regenerated classical predictions (IDs only, no comment text), losses, and test output.
