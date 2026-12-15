# icpc-kit

ICPC の過去問を、本番と同じ形式（時間・判定・ペナルティ）で模擬するためのキットです。
公式サイトのジャッジデータ（zip / tar.gz）を `data/` に入れて `start` するだけで、その年の環境ができてタイマーが始まります。
過去の大会の設定（問題・判定方法・時間制限）は、すべて `contests/` に入っています。

## 初期設定

```bash
source init.sh   # 新しいターミナルを開くたびに実行（~/.zshrc に書いておくと楽）
check            # 最後に All required checks passed. と出れば OK
```

## 模擬コンテストの流れ

### 1. ジャッジデータを置く

公式サイトからダウンロードしたジャッジデータを、**名前を変えずにそのまま** `data/` に入れます。

```bash
mv ~/Downloads/judgedata.zip data/
```

どの大会のデータかは、ファイルの中身（sha256）で見分けるので、名前は何でもかまいません。
ただし、どの年も `judgedata.zip` という名前で配られていることが多いので、`data/` に同じ名前のファイルがあるときは、上書きしないように別の名前（`judgedata-2025.zip` など）にしてください。
`start` を何も付けずに実行すると、使える大会の一覧と、データが入っているかどうかが出ます。

```
$ start
使える大会（○ = data/ にジャッジデータあり）:
  ○  2026-asia       ICPC 2026 Asia Yokohama Regional
  -  2025-asia       ICPC 2025 Asia Yokohama Regional
  ...
```

データがない大会を `start` すると、ダウンロード先が表示されます。

### 2. 始める

```bash
start 2026-asia
cd Asia/2026
```

問題ごとのフォルダ（`A/` 〜 `M/`）ができて、5時間のタイマーが始まります。

### 3. 解く

各問題のフォルダで、`main.cpp` を書いて確かめます。

```bash
cd A
t     # test/ のサンプルで確かめる（記録しない）
st    # 本番のテストデータで判定して、提出として記録する
```

```
$ st
A: WA  ケース 007  (最大 0.12 秒 / 制限 2 秒)
  詳しく見る: st -c 007
残り 3:12:05 ｜ 3完 ペナルティ 180
```

サンプルは `test/sample-1.in` と `test/sample-1.out` に問題文から貼ります（`sample-2` 以降も同じ）。

### 4. 順位表を見る

```bash
ct        # 残り時間・問題ごとの結果・ペナルティ
ct watch  # 1秒ごとに更新し続ける（別のターミナルに出しておく用）
```

```
ICPC 2026 Asia Yokohama Regional（2回目）
経過 1:47:55 / 5:00:00（残り 3:12:05、終了 16:00）

問題  今回       前回（12/10）
A     AC 0:42 +1  x +1
C     AC 0:30     AC 0:30
...
```

`AC 0:42 +1` は「開始から42分でAC、その前に不正解1回」、`(AC 6:12)` は「コンテスト後にAC」です。
ペナルティは ICPC と同じく「AC した時刻（分）＋ 不正解1回につき20分」で、CE は数えません。

### 5. 終わったあと・もう一度やるとき

- コンテストが終わったあとも `st` で判定できます。結果は「コンテスト後」として記録され、ペナルティには入りません。
- もう一度 `start 2026-asia` すると、前回のフォルダ（コードと記録）は `archive/2026-asia/<開始日時>/` に移り、新しく始まります。`ct` には前回の結果が並んで出ます。
- コンテスト中に `start` したときは、やり直すか確認されます（`-y` を付けると確認なし）。

## コマンド一覧

| コマンド | 役割 |
| --- | --- |
| `start <大会名>` | 作業フォルダを作ってコンテストを始める（前回分は archive へ） |
| `t` | `test/` のサンプルで確かめる |
| `st` | 本番のテストデータで判定して記録する。`st -c 7` でケース 007 だけ詳しく見る（記録しない） |
| `ct` | 残り時間と順位表。`ct watch` で常に表示 |
| `rt` | ランダムテスト（下記） |
| `ace` | AtCoder Library を展開して提出用の `submit.cpp` を作る |
| `check` | 環境の確認 |

## 収録している大会

| 大会 | 年 |
| --- | --- |
| アジア地区（`<年>-asia`） | 2014（東京）、2017（つくば）、2019〜2026（横浜） |
| 国内予選（`<年>-domestic`） | 2019〜2026 |

時間制限・誤差・判定方法は、各年の公式の問題文とジャッジデータの説明から写しています。
どの大会も、想定解をそのまま出力すると AC、判定プログラムのある問題では空の出力が WA になることを確かめてあります。

- 2015・2016・2018年のアジア地区は、ジャッジデータが zip などで公開されていないので入っていません。2018年以前の国内予選も同じです。
- 2024年までの国内予選は、手元で実行して出力を提出する方式で、時間制限がありませんでした。キットでは目安として30秒にしています。

## 年ごとの設定ファイル（`contests/`）

大会ごとの「問題・判定方法・時間制限」は、`contests/<大会名>.ini` に書きます。
`start` はこのとおりに環境を作り、ジャッジデータの中身が設定と食い違っていたら止まります。

```ini
[contest]
title     = ICPC 2026 Asia Yokohama Regional
directory = Asia/2026          ; 作業フォルダの場所
minutes   = 300                ; コンテストの長さ（分）
archive   = 2026-asia.zip      ; data/ に置くときのおすすめの名前（実際は sha256 で見分ける）
url       = https://...        ; ジャッジデータのダウンロード先
sha256    = d6f0c16e...        ; どのファイルがこの大会のデータかを見分ける値
statement = https://...        ; 問題文
problems  = A B C D E F G H I J K L M

[default]
judge      = exact             ; 何も書かない問題の判定方法
time_limit = 2
cases      = judgedata/{problem}  ; 展開したデータの中で、テストケースがあるフォルダ

[D]
judge      = interactive       ; インタラクティブ（AC は終了コード 42）
interactor = interactor.cc

[E]
judge   = checker              ; 答えが複数ある問題（AC は終了コード 0）
checker = output_checker.cc

[F]
judge      = float             ; 小数
error      = either            ; either（絶対誤差か相対誤差）/ absolute / relative
eps        = 1e-6
time_limit = 6
```

| judge | 判定方法 |
| --- | --- |
| `exact` | 空白区切りで完全一致 |
| `float` | 数値は `eps` までの誤差を許す |
| `checker` | 判定プログラムで判定（`checker 入力 出力 想定解`） |
| `interactive` | インタラクターとやり取りして判定（DOMjudge 形式） |

年によってジャッジデータの形が違うので、次の項目で合わせています。

| 項目 | 意味 | 例 |
| --- | --- | --- |
| `cases` | テストケースがあるフォルダ | `data`（全問が1つのフォルダ）、`icpc2019data/{problem}` |
| `inputs` | 入力ファイルの名前のパターン（既定は `*.in`） | `{problem}[0-9]*`（国内予選の `A1`〜`A4`） |
| `checker_args` | 判定プログラムに渡す引数（既定は `{in} {out} {ans}`） | `{in} {ans} {feedback}` |
| `checker_stdin` | `out` なら、解答の出力を判定プログラムの標準入力に流す | DOMjudge 形式の判定プログラム |
| `ac_exit_code` | AC のときの終了コード（チェッカーは既定 0、インタラクティブは 42） | `42` |
| `note` | `start` のときに表示する注意書き | |

想定解は、入力が `X.in` なら `X.ans`（なければ `X.out`）、拡張子がない `X` なら `X.ans` を使います。
問題ごとの zip が中に入っている年（2014年）は、自動で展開します。

新しい年を追加するときは、既存のファイルをコピーして、問題文を見ながら時間制限・誤差・判定方法を書き換えます。
`sha256` はデータを `data/` に入れてから `shasum -a 256 data/<名前>` で調べます。

## フォルダ構成

```
icpc-kit/
├── contests/   年ごとの設定（Git で管理）
├── data/       ジャッジデータ（zip / tar.gz）と、その展開先（Git で管理しない）
├── Asia/       start が作る作業フォルダ（Git で管理しない）
├── Domestic/   同上（国内予選）
├── archive/    過去の回（Git で管理しない）
├── bin/        コマンド
├── scripts/    コマンドの中身（共通部分は scripts/core/）
├── template/   main.cpp などのテンプレート
├── third_party/testlib/  一部の年の判定プログラムに必要な testlib.h
└── ac-library/
```

ジャッジデータは大会運営の配布物なので、`data/`・作業フォルダ・`archive/` は `.gitignore` で Git から外しています。
`git add -f` で無理に追加しないでください。

`start` は大会ごとにデータを `data/<大会名>/` へ展開します（大きい年は 1GB ほど）。
ディスクが足りなくなったら、使い終わった大会の `data/<大会名>/` を消してかまいません（次の `start` で展開し直します）。

## 本番の環境について

ICPC 2026 横浜大会（アジア地区）の判定は `g++ -std=gnu++20 -O2`（GCC 13）です。
`t`・`st`・`rt` も `-std=gnu++20` でコンパイルするので、C++23 にしかない機能（`std::print`、`string::contains` など）を使うと手元で CE になります。

macOS ではスタックが 8MB しかないため、コンパイル時に 512MB へ広げています（Linux では `ulimit -s unlimited`）。
深い再帰でも、本番で通るものは手元でも通ります。メモリ制限はチェックしていません。

## ランダムテスト

問題のフォルダで実行します。初めて使うと `randomTest/gen.cpp`（入力の生成）と `randomTest/naive.cpp`（愚直解）ができるので、書いてからもう一度実行します。

```bash
rt                  # 100回テスト（タイムアウト2秒）
rt 1000             # 1000回テスト
rt -s 1000          # WA が出たケースを test/sample-k.in, sample-k.out に保存
rt --timeout 5 1000 # タイムアウトを変える
```

## ACL

ローカルでは `#include <atcoder/all>` などが使えます。提出前に `ace` で展開して `submit.cpp` を作ります。

## 開発者向けテスト

キット自体を修正したら、次を実行します。GitHub Actions でも push / pull request のたびに macOS と Ubuntu 24.04 で実行します。

```bash
env PYTHONDONTWRITEBYTECODE=1 python3 scripts/kit_check/kit_check.py
```
