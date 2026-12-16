<div align="center">

[![English](https://img.shields.io/badge/Language-English-00d2ff?style=for-the-badge)](README.md)
[![日本語](https://img.shields.io/badge/言語-日本語-ff6b2b?style=for-the-badge)](README_JA.md)
[![Web Studio](https://img.shields.io/badge/起動-Web_Soundboard_Studio-16e056?style=for-the-badge)](https://kariagepompadour.github.io/Cardputer-ADV-Soundboard/)
[![ファームウェアをダウンロード](https://img.shields.io/badge/Download-Firmware_v7.8-007ACC?style=for-the-badge)](https://github.com/kariagepompadour/Cardputer-ADV-Soundboard/releases/tag/v7.8)
[![M5Burnerでの導入手順](https://img.shields.io/badge/M5Burner-Install-ff6b2b?style=for-the-badge)](#m5burner)


# 🎛️ Cardputer ADV Soundboard

**M5Stack Cardputer ADV 向けの子どもも楽しく遊べる36キー・サウンドボード＆16×16ドット絵アニメプレイヤー（ブラウザ完結の音声トリミング＆ドット絵スタジオ付き）**

</div>

---

<a href="./poster_JA.png"><img src="./poster_JA.png" align="right" width="34%" alt="Cardputer ADV Soundboard 紹介ポスター"></a>

## ✨ 主な特徴

* **実機準拠の階段状4段キー配列（全36キー：`1–0`, `A–Z`）：** Cardputer ADV の物理キーボード配列（3行目の `A` が `W` の真下、4行目の `Z` が `S` の真下）に完全対応。Webスタジオ側の各キーボタン内にも16×16の待機（IDLE）ドット絵サムネイルを表示します。
* **36種類の定番サウンド＆2コマアニメを初期搭載：** パトカー・消防車・踏切などの乗り物、犬・猫・ゾウなどの動物、太鼓・ピンポン音、8bitレトロゲーム効果音などを標準収録しています。待機中は `IDLE` で静止し、音が鳴っている間だけ2コマアニメが動きます。
* **キーを押し直して再生：** 例えばTを押して選び、もう一度Tを押すと音とアニメーションが始まります。長押しでは繰り返しません。
* **一覧と拡大表示**　Escで切り替えます。一覧で3秒間入力がないと選択中の絵が拡大されます。
* **ブラウザだけで完結する Webスタジオ（`index.html`）：** WAV/MP3のトリミング、速度・ピッチ・音量調整、16×16ドット絵（IDLE / PLAYING）の編集、誤消去を防ぐ **`↩ 元に戻す（Undo）`**、`.json` プロジェクト保存、`sound_pack.h` の書き出しが可能です。

<br clear="all">

---

## 🚀 はじめ方（v7.8）

**Arduino IDEで初めて書き込むときは、次の3ファイルをすべて `Cardputer-ADV-Soundboard/` フォルダの直下に置きます。** 音声やドット絵を変更するときは、`sound_pack.h` だけを差し替えて、再度ビルドして書き込みます。

| ファイル | 役割 |
| --- | --- |
| `Cardputer-ADV-Soundboard.ino` | Arduino IDEで開くプログラム本体。キー操作、画面表示、音声再生を制御します。 |
| `opening.h` | 起動画面の画像データ。元のPNG画像は不要です。 |
| `sound_pack.h` | 音声、キー割り当て、名前、2コマのドット絵、アニメーション間隔。標準版は36音です。 |

書き込み後は、本体のフラッシュメモリだけで動作します。SDカードやPCとの接続は不要です。

### GitHub Releases から入手する

[v7.8 の配布ページ](https://github.com/kariagepompadour/Cardputer-ADV-Soundboard/releases/tag/v7.8) の **Assets** から、以下の2ファイルを同じフォルダに保存します。

- `Cardputer-ADV-Soundboard-v7.8.merged.bin` — 起動画面と36音を含む Cardputer ADV 用の結合済みファームウェア（4 MiB）
- `SHA256SUMS.txt` — ダウンロードしたファイルの照合用

macOSでは保存先のフォルダで `shasum -a 256 -c SHA256SUMS.txt` を実行し、結果が `OK` であることを確認します。結合済みファイルは先頭アドレス `0x0` から書き込みます。既存のランチャー、ファームウェア、設定が上書きされるため、必要なデータを先にバックアップしてください。

<a id="m5burner"></a>

### A. M5Burnerで書き込む

M5Burnerで配布済みのファームウェアを使う場合、上の3ファイルは不要です。

1. M5Burnerで `Cardputer ADV Soundboard` を検索し、対象機種とバージョンを確認します。
2. Cardputer ADVをUSB-Cで接続し、ポートを選んで **Burn** を押します。該当版が見つからない場合は手順Bを使ってください。

### B. Arduino IDEで書き込む

標準の36音をそのまま使う場合は、上の3ファイルをそろえて手順4へ進みます。

1. **Webスタジオで編集する：**
   [Web Soundboard Studio](https://kariagepompadour.github.io/Cardputer-ADV-Soundboard/) を開きます（またはローカルの `index.html` を Chrome / Safari / Edge で開きます）。
   * 4段キー配列のボタンをクリックして選択し、もう一度クリックして試聴します。
   * `.wav` または `.mp3` ファイルをドロップして開始・終了位置や音量を調整し、**`⚡ 音声をこのスロットに保存`** を押します。
   * 16×16ドット絵エディタで **IDLE（待機中）** と **PLAYING（発音中）** の2コマを描画します（36種類のプリセットから選ぶこともできます）。
2. **`sound_pack.h` を書き出す：**
   画面上部の **`⬇ sound_pack.h 書き出し`** をクリックして `sound_pack.h` をダウンロードします。
3. **音声データを差し替える**
   書き出したファイルを `sound_pack.h` という名前で上記フォルダに上書きします。`.ino` と `opening.h` はそのまま残します。
4. **`Huge APP` を選択して Arduino IDE でコンパイル＆書き込み：**
   * **Arduino IDE** で `Cardputer-ADV-Soundboard/Cardputer-ADV-Soundboard.ino` を開きます。
   * ボードに **`M5Cardputer`**（ESP32S3）を選択します（未導入の場合はライブラリマネージャから `M5Cardputer` をインストールしてください）。
   * 上部メニューの **ツール → Partition Scheme** から **`Huge APP (3MB No OTA/1MB SPIFFS)`** を選択します（初期設定のパーティションでは音声データ容量オーバーでコンパイルエラーになるため必須です）。
   * **マイコンボードに書き込む（Upload）** を実行します。

> **⚠️ `.json` と `sound_pack.h` の違いにご注意ください：**
> * **`保存 (.json)`** は、あとでWebスタジオに読み込んで編集を再開するためのプロジェクトデータです（Arduinoフォルダには入れません）。
> * **`sound_pack.h 書き出し`** は、実機ファームウェアに焼き込むためのC言語ヘッダファイル（16kHzモノラルWAV＋ドット絵配列）です。

---

## 🎮 実機（Cardputer ADV）での操作方法

起動画面に **PRESS ANY KEY TO START** と表示されたら、キーボードのどれか1つを押して離します。最初のキー入力では音は鳴らず、アイコン一覧が開きます。カーソルで選んだ場合も、選択中の英数字キー、Enter、Spaceのいずれかで再生します。一覧で3秒間入力がないと、選択中の絵だけが無音で拡大されます。Escでいつでも一覧と拡大表示を切り替えられます。

| キー / ショートカット | 動作 |
| :--- | :--- |
| **`1`–`0`**, **`A`–`Z`** | 別のキーで選択。選択中のキーは押すたびに先頭から再生 |
| **`◀` / `▶`**（または `,` / `/`） | 前 / 次のサウンドへ移動 |
| **`▲` / `▼`**（または `;` / `.`） | 実機の4段配列に沿って上下に移動 |
| **`SPACE`** または **`OK ↵`**（`ENTER`） | 選択中の音を再生＆2コマアニメーション開始 |
| **`+` / `-`** | 音量アップ / ダウン（5段階） |
| **`Fn` + `-`** | 表示言語の切替（**英語** ↔ **日本語ローマ字**） |
| **Esc** | 一覧と拡大表示の切り替え |

---

## 📦 配布者向けのM5Burner用バイナリ作成手順

1. 上記3ファイルを同じフォルダに置き、Arduino IDEでスケッチを開きます。ボードは **M5Cardputer**、Partition Schemeは **Huge APP (3MB No OTA/1MB SPIFFS)** を選択します。
2. **スケッチ → コンパイル済みのバイナリを出力** を実行します。
3. 出力先で結合済みの `Cardputer-ADV-Soundboard.ino.merged.bin` を確認し、M5Burnerに書き込みアドレス `0x0` で登録します。通常の `.ino.bin` はアプリ本体のみなので、`0x0` に書き込まないでください。

起動画面の収録音数は `sound_pack.h` の `TOTAL_SOUNDS`、バージョン番号はスケッチの `FW_VERSION` から表示します。リリース時に番号だけを変える場合は画像の作り直しは不要です。

---

## 📄 ライセンス

MIT License — Developed by **KARIAGEPOMPADOUR**
