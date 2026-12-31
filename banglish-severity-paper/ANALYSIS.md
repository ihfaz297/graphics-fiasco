# Analysis and inconsistency report

Covers the two result sets (classical notebook `banglish.ipynb`, transformer notebook `bhs3.ipynb`) behind `main.pdf`. All numbers are holdout macro-F1 (n = 1,607) unless stated.

## Must be settled before submission

1. **BanglaHateBERT was first trained from random weights. Fixed by retraining.** The original notebook log says `Loading weights: 0it`: the checkpoint holds BERT weights but was opened as an ELECTRA model. Loading it with `BertForSequenceClassification` restores every encoder weight (`scripts/train_fixed.py`). Same folds, seeds and hyperparameters, but run on a CPU in bfloat16, not on a GPU.

   | BanglaHateBERT | CV accuracy | CV macro-F1 | Holdout accuracy | Holdout macro-F1 |
   |---|---|---|---|---|
   | Original run (random weights) | 0.628 | 0.528 | 0.632 | 0.527 |
   | Retrained (real weights) | 0.615 | 0.511 | 0.625 | 0.522 |

   The real weights do not help: slightly worse in CV (p = 0.011), no detectable difference on the holdout set (p = 0.51). The paper reports the retrained model and keeps the random run as a control.
2. **MuRIL collapsed in training.** It predicts Level 3 for all 1,607 holdout comments with practically identical probabilities (QWK = 0). This is a failed run, not evidence about MuRIL's language ability. The logs do not show which setting caused it.
3. **Dataset facts are missing.** Nothing in the files states how many comments come from BanTH and how many from Mendeley, who assigned the severity labels, the guideline, or the inter-annotator agreement. The red placeholder in Section III-A needs this, as do the author fields. That the data comes from these two sources is taken from the message, not verified against the files.

## What changed from the original results

- All models are now scored on the same five CV folds, with accuracy and macro-F1. The 10 classical models were rerun for this, so their holdout scores also come from the rerun.
- The reported ensemble uses five encoders. MuRIL is left out as a failed run. This was decided after seeing the results, and the paper says so.

| Ensemble | CV accuracy | CV macro-F1 | Holdout accuracy | Holdout macro-F1 |
|---|---|---|---|---|
| Original six (BanglaHateBERT with random weights) | 0.757 | 0.682 | 0.772 | 0.686 |
| **Five encoders, no MuRIL (reported)** | 0.757 | 0.679 | 0.769 | 0.687 |
| Four encoders, no MuRIL or BanglaHateBERT | 0.758 | 0.686 | 0.763 | 0.681 |

The four-encoder version is better on CV macro-F1 but not on the holdout set. Both are in Table V of the paper.

## Why the results look the way they do

**Classical models.** The good ones are the linear models with character n-grams (0.625-0.635). They are not better than the transformers overall:

| Comparison | Difference in macro-F1 | McNemar p (accuracy) |
|---|---|---|
| BanglaBERT vs SVM (combined) | +0.022, CI [-0.007, 0.052] | 0.59, no difference shown |
| mBERT vs SVM (combined) | +0.000 | 0.39, no difference shown |
| BanglaBERT vs LR (character) | +0.020, CI [-0.007, 0.047] | 0.006, BanglaBERT more accurate |
| SVM (combined) vs XLM-R | +0.029 | 0.014, SVM more accurate |

- Spelling variation: 15.9% of holdout word tokens are unseen in development, against 4.2% of character n-grams.
- Levels 4-6 carry strong keywords, and the median comment is 6 words long.
- Tree models are weak. They see 300 SVD components and lean to Level 3 (random forest: 97% recall on Level 3, 4% on Level 1).

**Ensemble (0.687).** Significantly better than BanglaBERT (p < 0.001).
- Errors of the five members correlate at only 0.44-0.53. At least one is right on 89.1% of comments.
- It fixes 133 BanglaBERT errors and adds 66. Of the net +67, 66 come from Level 3; Levels 2, 4 and 6 lose slightly.
- The work is done mainly by BanglaBERT, BanglishBERT and mBERT.

**BanglaHateBERT (0.522).** Its training was normal, so this is a genuine result. 91% of its vocabulary is Bangla script, only 25% of Banglish words stay whole, and "kutta" splits into `k`, `##ut`, `##ta`. Script mismatch is the likely cause, but it was not tested directly.

**MuRIL.** Its training loss stays near 0.598, the value for a predictor that ignores its input. "It does not know Roman script" is the wrong explanation: MuRIL was pre-trained on transliterated text too.

## Other inconsistencies and ambiguities

| # | Issue | Handling in the paper |
|---|---|---|
| 4 | Original CV was not comparable across families: classical used 5,621 rows with StratifiedKFold, transformers 6,425 rows with StratifiedGroupKFold | Fixed: classical models rerun on the transformer folds |
| 5 | The best classical model depends on the criterion: SVM-char (CV), LR-char (validation and holdout macro-F1), SVM-combined (holdout accuracy, QWK, MAE) | All reported; no single winner claimed |
| 6 | 8,032 rows but 8,005 unique texts. `drop_exact_duplicates=True` is set but nothing is dropped. Six texts are in both development and holdout | Stated |
| 7 | Two texts carry conflicting labels: rows 150/7251 (Level 3 vs 1) and 5504/7998 (Level 3 vs 6) | Not changed |
| 8 | The file is named `Final_Balanced_Dataset`, but Level 3 is 48.2% and Level 6 is 7.0% | Described as imbalanced |
| 9 | Config says `loss_type: weighted_ce`; the code actually trains class-weighted CORN (ordinal) | Described as CORN |
| 10 | Class weighting differs: "balanced" (LR, SVM, RF, LightGBM), none (CNB, XGBoost), square-root with a 1.5 boost for Levels 1-2 (transformers) | Stated |
| 11 | `bhs3.ipynb` output stops during BanglaBERT's final refit, so there are no logs for the final MuRIL, BanglaHateBERT, mBERT and XLM-R refits. For BanglaHateBERT, the loading failure is seen in the CV logs; the refit calls the same function | Diagnosis rests on CV logs and saved probabilities |
| 12 | Classical holdout predictions were not saved, only scores. All 10 were rerun: CNB and SVMs match the original scores, LR is within 0.003 accuracy; random forest, XGBoost and LightGBM differ more (macro-F1 0.435, 0.552, 0.577 against the original 0.440, 0.542, 0.555) | Tables and tests use the rerun |
| 13 | MuRIL's CV macro-F1 is 0.200 as a fold mean and 0.234 pooled | Fold mean reported |
| 14 | Confident learning (on the original six runs) flags 1,062 development rows (16.5%) as possible label errors; the review sheet is empty | Reported as unverified |
| 15 | Classical figures jump from Figure 2 to Figure 4 | New figures made |

**In the reference papers**
- Tanvir et al., reference [14] ("BanglaLLM", arXiv 2404.12345) points to an unrelated physics paper. Do not copy that citation.
- Tanvir et al. say high-severity classes exceed 0.90 precision, but their table gives 0.87 for Violence.

## Files

- `EXPERIMENTS.md`: audit of every experiment, with full result tables and history.
- `first-draft/`: the first version of the paper, unchanged.
- `main.tex`, `main.pdf`, `figures/`: the paper (IEEE conference format, 6 pages). Upload `main.tex` and `figures/` to Overleaf to edit.
- `scripts/`: analysis code. Set `BHS_ROOT` to a folder containing `z2/BHS/` (the unzipped second archive) and a `work/` folder; run `classical.py`, `stats.py`, `classical_cv.py`, `train_fixed.py bhb 0` to `5`, `final.py`, then `figs_final.py`. `ensemble_analysis.py`, `combos.py` and `figs.py` belong to the earlier version.
- `results/`: `final_metrics.csv` and `final_output.txt` hold the numbers in the paper; `banglahatebert_retrained/` has the new probabilities and logs. No comment text is included. `all_combinations.csv` and the other output files predate the retraining.
