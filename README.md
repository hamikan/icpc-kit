# icpc-kit

ICPC の過去問を、本番と同じ形式（時間・判定・ペナルティ）で模擬するためのキットです。
ジャッジデータの zip を置いて `start` するだけで、その年の環境ができてタイマーが始まります。

## 初期設定

```bash
source init.sh   # 新しいターミナルを開くたびに実行（~/.zshrc に書いておくと楽）
check            # 最後に All required checks passed. と出れば OK
```

## 模擬コンテストの流れ

### 1. ジャッジデータを置く

公式サイトからジャッジデータの zip をダウンロードし、`data/` に大会名の名前で置きます。

```bash
cp ~/Downloads/judgedata.zip data/2026-asia.zip
```

置く名前とダウンロード先は `contests/<大会名>.ini` に書いてあります。
名前を間違えたり、違う zip を置いたりした場合は、`start` が教えてくれます。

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

## 年ごとの設定ファイル（`contests/`）

大会ごとの「問題・判定方法・時間制限」は、`contests/<大会名>.ini` に書きます。
`start` はこのとおりに環境を作り、zip の中身が設定と食い違っていたら止まります。

```ini
[contest]
title     = ICPC 2026 Asia Yokohama Regional
directory = Asia/2026          ; 作業フォルダの場所
minutes   = 300                ; コンテストの長さ（分）
zip       = 2026-asia.zip      ; data/ に置く zip の名前
zip_root  = judgedata          ; zip の中で、問題フォルダが並んでいるフォルダ
url       = https://...        ; ジャッジデータのダウンロード先
sha256    = d6f0c16e...        ; zip が本物か確かめるための値
statement = https://...        ; 問題文
problems  = A B C D E F G H I J K L M

[default]
judge      = exact             ; 何も書かない問題の判定方法
time_limit = 2

[D]
judge      = interactive       ; インタラクティブ（AC は終了コード 42）
interactor = interactor.cc

[E]
judge   = checker              ; 答えが複数ある問題（AC は終了コード 0）
checker = output_checker.cc

[F]
judge      = float             ; 小数（絶対誤差か相対誤差が eps 以下なら正解）
eps        = 1e-6
time_limit = 6
```

| judge | 判定方法 |
| --- | --- |
| `exact` | 空白区切りで完全一致 |
| `float` | 数値は `eps` までの誤差を許す |
| `checker` | 判定プログラムで判定（`checker 入力 出力 想定解`） |
| `interactive` | インタラクターとやり取りして判定（DOMjudge 形式） |

判定プログラムの終了コードが違う大会では、`ac_exit_code = 42` のように書けます。

新しい年を追加するときは、既存のファイルをコピーして、問題文を見ながら時間制限・誤差・判定方法を書き換えます。
`sha256` は zip を置いてから `shasum -a 256 data/<名前>.zip` で調べます。

## フォルダ構成

```
icpc-kit/
├── contests/   年ごとの設定（Git で管理）
├── data/       ジャッジデータの zip と、その展開先（Git で管理しない）
├── Asia/       start が作る作業フォルダ（Git で管理しない）
├── Domestic/   同上（国内予選）
├── archive/    過去の回（Git で管理しない）
├── bin/        コマンド
├── scripts/    コマンドの中身（共通部分は scripts/core/）
├── template/   main.cpp などのテンプレート
└── ac-library/
```

ジャッジデータは大会運営の配布物なので、`data/`・作業フォルダ・`archive/` は `.gitignore` で Git から外しています。
`git add -f` で無理に追加しないでください。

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
