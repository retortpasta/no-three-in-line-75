# Restricted searches on the 75 by 75 grid

**Yusuke Saito** · 11 December 2026 · AI-assisted with OpenAI Codex · Unrefereed

[Paper (PDF)](paper/main.pdf) · [Proof and sources](research.md) · [LaTeX](paper/main.tex) · [Verification runs](https://github.com/retortpasta/no-three-in-line-75/actions) · [Research index](https://github.com/retortpasta/integer-sequence-proofs/blob/main/SEVEN.md)

## 75×75格子の149点探索

近接サイズの4配置を基に、行・列の挿入削除と巡回移動を組み合わせた128,261,250通りを検査しました。149点に達するには、各出発配置から少なくとも13点を外す必要があります。

![Illustration](figure.png)

## Reproduction

Run from the repository root with Python 3.11 or later. The full computations and compiler requirements are described in [the research note](research.md).

```sh
python3 -I -B verify.py --full
```

Rebuild the paper from the repository root with XeLaTeX and the Latin Modern fonts.

```sh
xelatex -output-directory=paper paper/main.tex
xelatex -output-directory=paper paper/main.tex
```
