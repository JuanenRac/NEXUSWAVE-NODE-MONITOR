<p align="center">
  <img src="images/NEXUSWAVE_BANNER.svg" alt="NEXUSWAVE-NODE-MONITOR banner" width="100%">
</p>

# NEXUSWAVE-NODE-MONITOR

<p align="center">
  <a href="README.md">English</a> |
  <a href="README_spa.md">Español</a> |
  <a href="README_deu.md">Deutsch</a> |
  <a href="README_fra.md">Français</a> |
  <a href="README_ita.md">Italiano</a> |
  <b>日本語</b> |
  <a href="README_zho.md">简体中文</a> |
  <a href="README_por.md">Português</a>
</p>

### 音声・MPX・RDSのモニター兼アナライザー

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.1-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-scaffolding-94a3b8.svg" alt="Maturity">
</p>

---

**現状:** バージョン0.0.1は骨組みです。最小限の構成とそのテストがあるだけで、以下の機能は予定です。実機では何も試していません。

## 概要

NEXUSWAVEは、アナログFM放送を生成、処理、配信、監視、制御するためのノード、サブシステム、ツールからなるモジュール式プラットフォームです。MPXベースバンドを扱い、RFの生成や増幅は行いません。

音声、MPX、RDS、復調FMを測定・記録する独立した装置で、実測値、計算値、推定値を区別します。変換器、受信機、プラットフォームは未定です。

## プロジェクトの状況

🟢 完了・検証済み · 🟡 既知の制限付きで動作 · 🟠 一部のみ、または未検証 · 🔴 未対応

| 項目 | 状態 | 意味 |
|---|---|---|
| ソフトウェア | 🟠 | 最小限の骨組み。予定の機能は未実装です。 |
| テスト | 🟠 | テストは骨組みのみが対象です。 |
| ハードウェア | 🔴 | 実機では何も動かしていません。 |
| ドキュメント | 🟠 | 8言語のREADMEと初期メモ。コードとともに拡充します。 |

## 予定する範囲

- レベルとパイロットの測定
- RDSの読み取りと音声の取り込み
- しきい値を超えたときのアラーム

## アーキテクチャ

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-NODE-MONITOR - アーキテクチャ" width="100%">
</p>

主な構成要素: Level and pilot measurement, Capture.

## リポジトリの構成

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-NODE-MONITOR - リポジトリの構成" width="100%">
</p>

## 使い始める

リポジトリをクローンし、検査とテストを実行します（Python 3.11以降。その他のツールはリポジトリの言語によります）。

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-NODE-MONITOR.git
cd NEXUSWAVE-NODE-MONITOR
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## 基本ルール

- ここにあるものは実機で検証していません。結果は文書、テスト、シミュレーターによるものです。
- 重要な保護は物理回路か独立した制御器が担い、どの権限やコマンドでも無効にできません。各ノードは自律性を保ちます。
- ベンチではダミーロードを使うかRF段を接続せず、国の法令を守ってください。

## 関連リポジトリ

[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX) · [NEXUSWAVE-NODE-RDS](https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS) · [NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR) · [NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL) · [NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS) · [NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE) · [NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)

## ライセンス

GPL-3.0-or-later。[LICENSE](LICENSE)を参照。第三者のコードを再利用する前にライセンスを確認してください。
