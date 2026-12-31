# Experiment audit

Audit of the work behind `main.pdf`, as of 31 December 2026. Every number comes from a file in `results/` or from the original notebooks' saved outputs. `ANALYSIS.md` explains why the models behave as they do.

## 1. Status at a glance

| Work | Status |
|---|---|
| 10 classical models on shared folds | Completed (rerun) |
| 6 encoders, 5-fold CV and holdout | Completed (original GPU runs) |
| BanglaHateBERT with its real weights | Completed (retrained) |
| MuRIL | Ran, but training collapsed; not a valid measure of the model |
| Soft-voting ensembles | Completed |
| Hybrids by averaging probabilities | Completed |
| A jointly trained hybrid (for example BanglishBERT + MuRIL in one network) | **Not implemented** |
| "BanglishBERT-M" (named in pull request 1) | **No code or results found in the files received** |

## 2. Data and splits

| Part | Comments | Level 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|---|
| Development | 6,425 | 796 | 477 | 3,098 | 645 | 960 | 449 |
| Holdout | 1,607 | 199 | 120 | 775 | 161 | 240 | 112 |
| Total | 8,032 | 995 | 597 | 3,873 | 806 | 1,200 | 561 |

- The holdout is a stratified 20% split (seed 42), identical for every model.
- CV uses five stratified group folds of 1,282 to 1,287 comments. Identical texts stay in one fold.
- No rows were removed, downsampled or upsampled. The file has 8,005 unique texts.
- After CV, each model is refitted on all 6,425 development comments and scored once on the holdout.

**Split correction.** The original classical CV used 5,621 comments with different folds, plus 804 for validation, so it could not be compared with the transformer CV. The classical models were rerun on the transformer folds. The holdout did not change.

## 3. Classical models

TF-IDF with sublinear term frequency and minimum document frequency 2: word 1-2-grams (7,877 features), character 3-5-grams (28,540), or both (36,417). Vectorizers are fitted on training rows only. LR and SVM use balanced class weights. Tree models use 300 SVD components.

| Model | CV accuracy | CV macro-F1 | Holdout accuracy | Holdout macro-F1 | QWK | MAE |
|---|---|---|---|---|---|---|
| Complement naive Bayes, word | 0.668 ± 0.015 | 0.559 ± 0.010 | 0.673 | 0.558 | 0.592 | 0.604 |
| Logistic regression, word | 0.644 ± 0.012 | 0.576 ± 0.019 | 0.643 | 0.580 | 0.606 | 0.659 |
| Logistic regression, character | 0.704 ± 0.019 | 0.647 ± 0.026 | 0.696 | 0.635 | 0.666 | 0.558 |
| Logistic regression, combined | 0.702 ± 0.011 | 0.635 ± 0.018 | 0.696 | 0.633 | 0.663 | 0.556 |
| Linear SVM, word | 0.668 ± 0.011 | 0.572 ± 0.010 | 0.676 | 0.585 | 0.618 | 0.591 |
| Linear SVM, character | 0.725 ± 0.012 | 0.644 ± 0.019 | 0.708 | 0.625 | 0.654 | 0.534 |
| Linear SVM, combined | 0.717 ± 0.011 | 0.628 ± 0.016 | 0.721 | 0.633 | 0.673 | 0.504 |
| Random forest, SVD-300 | 0.637 ± 0.007 | 0.437 ± 0.015 | 0.635 | 0.435 | 0.492 | 0.630 |
| XGBoost, SVD-300 | 0.688 ± 0.009 | 0.542 ± 0.007 | 0.688 | 0.552 | 0.572 | 0.572 |
| LightGBM, SVD-300 | 0.689 ± 0.009 | 0.559 ± 0.007 | 0.698 | 0.577 | 0.604 | 0.562 |

## 4. Transformers and fine-tuning

Shared settings: class-weighted CORN ordinal loss (weights sqrt(N/6n), with a 1.5 boost for Levels 1 and 2), AdamW, learning rate 2e-5, weight decay 0.01, 10% warm-up, gradient clipping 1.0, batch size 16, 5 epochs, 128 tokens. The last epoch is used. The notebooks show no hyperparameter search.

| Model | CV accuracy | CV macro-F1 | Holdout accuracy | Holdout macro-F1 | QWK | MAE |
|---|---|---|---|---|---|---|
| BanglaBERT | 0.727 ± 0.010 | 0.649 ± 0.013 | 0.727 | 0.655 | 0.695 | 0.495 |
| BanglishBERT | 0.713 ± 0.014 | 0.645 ± 0.016 | 0.727 | 0.646 | 0.663 | 0.515 |
| mBERT | 0.708 ± 0.009 | 0.634 ± 0.013 | 0.710 | 0.634 | 0.652 | 0.544 |
| XLM-R | 0.654 ± 0.013 | 0.570 ± 0.010 | 0.690 | 0.604 | 0.609 | 0.599 |
| BanglaHateBERT, retrained | 0.615 ± 0.018 | 0.511 ± 0.021 | 0.625 | 0.522 | 0.513 | 0.719 |
| BanglaHateBERT, first run (random weights) | 0.628 ± 0.013 | 0.528 ± 0.013 | 0.632 | 0.527 | 0.559 | 0.681 |
| MuRIL (collapsed run) | 0.480 ± 0.051 | 0.200 ± 0.083 | 0.482 | 0.108 | 0.000 | 0.930 |

- **BanglaHateBERT was replaced, not removed.** The first run opened BERT weights as an ELECTRA model, so it trained from random weights. It was then retrained with the weights loaded: six runs, one per fold plus the final refit. The first run stays as a control without pre-training.
- **Retraining hardware.** CPU with bfloat16. The other encoders used a GPU with mixed precision.
- **MuRIL** predicts Level 3 for every holdout comment. It was not retrained: the model download was refused by a rate limit.

## 5. Hybrids and ensembles

All combinations average the members' predicted probabilities with equal weight. Nothing was trained jointly. All 127 combinations of the six encoders and character LR are in `results/all_combinations.csv`.

| Combination | CV accuracy | CV macro-F1 | Holdout accuracy | Holdout macro-F1 |
|---|---|---|---|---|
| BanglishBERT alone | 0.713 | 0.645 | 0.727 | 0.646 |
| BanglishBERT + MuRIL | 0.722 | 0.651 | 0.731 | 0.649 |
| BanglaBERT + mBERT (best pair by CV) | 0.747 | 0.673 | 0.757 | 0.676 |
| BanglishBERT + BanglaBERT + mBERT | 0.755 | 0.683 | 0.760 | 0.677 |
| Four encoders (no MuRIL, no BanglaHateBERT) | 0.758 | 0.686 | 0.763 | 0.681 |
| Four encoders + logistic regression (character) | 0.759 | 0.687 | 0.766 | 0.687 |
| **Five encoders, no MuRIL (reported in the paper)** * | 0.757 | 0.679 | 0.769 | 0.687 |
| All six encoders * | 0.756 | 0.678 | 0.772 | 0.684 |

\* Recomputed with the retrained BanglaHateBERT. `all_combinations.csv` predates the retraining, so its rows containing BanglaHateBERT use the first run.

- BanglishBERT + MuRIL gains 0.003 to 0.006 macro-F1 over BanglishBERT alone. The CV accuracy gain is significant (p < 0.001); the holdout gain is not (p = 0.42).
- The reported ensemble beats BanglaBERT by 0.032 holdout macro-F1 (95% CI 0.009 to 0.055, McNemar p < 0.001).
- The four-encoder version is better on CV macro-F1 and worse on holdout macro-F1. The paper reports both.

Holdout confusion matrix of the reported ensemble (rows: true level, columns: predicted level):

| | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| **1** | 91 | 17 | 71 | 1 | 8 | 11 |
| **2** | 31 | 34 | 37 | 11 | 2 | 5 |
| **3** | 55 | 16 | 674 | 9 | 14 | 7 |
| **4** | 1 | 7 | 10 | 137 | 4 | 2 |
| **5** | 2 | 1 | 14 | 1 | 218 | 4 |
| **6** | 5 | 4 | 4 | 2 | 15 | 82 |

## 6. History since the first draft

| Step | Commit | What changed |
|---|---|---|
| First draft | `5e0bec3` | 5-page paper, analysis and inconsistency report. Saved in `first-draft/` |
| Split correction and hybrid test | `a02161d` | Classical models rerun on the transformer folds; 127 combinations scored; BanglaHateBERT loading fix verified |
| Revised paper | `e267973` | BanglaHateBERT retrained; MuRIL taken out of the ensemble; CV accuracy added; tests, tables, figures and text updated; 6 pages |
| This audit | this commit | Audit, leakage check, first draft saved separately |

## 7. Critical assessment

**Leakage.** Six holdout comments also appear word for word in the development set. A wider check found 21 holdout comments that are near-copies of a development comment (character TF-IDF cosine of at least 0.9) and 47 at 0.8. Removing them barely moves the scores:

| Holdout rows | n | Ensemble F1 | BanglaBERT F1 | SVM (combined) F1 |
|---|---|---|---|---|
| All | 1,607 | 0.687 | 0.655 | 0.633 |
| Without near-copies at 0.9 | 1,586 | 0.687 | 0.655 | 0.633 |
| Without near-copies at 0.8 | 1,560 | 0.686 | 0.653 | 0.632 |

**Limitations**
- One seed per model, so seed-to-seed variation is unknown.
- MuRIL was dropped from the ensemble after its result was seen. Including it does not change the conclusions.
- The holdout was scored for many combinations. None was chosen by its holdout score, but it is no longer an untouched test set.
- BanglaHateBERT and its control ran on different hardware and with different model classes, so their comparison is not perfectly controlled.
- Classical and transformer models use different class weights.
- Script mismatch as the cause of BanglaHateBERT's weak score is an interpretation, not a tested result.

**Missing evidence**
- How many comments came from BanTH and how many from Mendeley.
- Who assigned the severity labels, the guideline, and inter-annotator agreement.
- Author names, affiliations and emails.
- Training logs for the final refits of MuRIL, mBERT and XLM-R. No model checkpoints were received.
- Any code or results for BanglishBERT-M.

**Is another experiment necessary?** Not for the paper's current claims. A trained hybrid would only be needed if the paper is meant to claim one.
