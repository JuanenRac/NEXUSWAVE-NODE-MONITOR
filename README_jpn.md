<!-- =============================================================================
NEXUSWAVE-NODE-MONITOR
Copyright (C) JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
GPL-3.0-or-later - see LICENSE
============================================================================= -->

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
  <img src="https://img.shields.io/badge/Version-0.0.6-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-scaffolding-94a3b8.svg" alt="Maturity">
</p>

---

**現状:** バージョン0.0.6。現時点では、動作する最初の部品があり、PC上の自動テストでのみ確認しています。以下のその他の機能は予定です。実機では何も試していません。

| | |
|---|---|
| テスト | 17 (`ctest`, `unittest`) |

## 概要

NEXUSWAVEは、アナログFM放送を生成、処理、配信、監視、制御するためのノード、サブシステム、ツールからなるモジュール式プラットフォームです。MPXベースバンドを扱い、RFの生成や増幅は行いません。

音声、MPX、RDS、復調FMを測定・記録する独立した装置で、実測値、計算値、推定値を区別します。変換器と受信機は未定です。 現在あるもの（PC上のテストでのみ確認）: 設定ファイルから読み込むレベル、パイロット、RDS、周波数偏移の警報限界と無音検出、期間の統計、テレメトリメッセージ audio.mpx.status、それを出力する模擬ノード。MPXサンプルの解析器（周波数偏移、パイロット、RDS、音声のレベル）、RDSデコーダー、PCプログラム mpx_monitor は模擬信号でのみ確認しています。ファームウェアは入力を解析せず、受信した信号を測定したことはありません。Waveshare ESP32-P4-ETH ボード向けのファームウェアには、ネットワーク、シリアルポートからの設定、署名付き更新（パッケージまたは GitHub から。どちらも既定で無効）もあります。ボード上では実行していません。チップ上では、シミュレーションの読み値（音声レベル、ピーク偏移、パイロットと RDS の注入量、無音）を出せます。起動のたびにオフになり、シリアルポートから有効にします。限界値で判定して MQTT でアラームを発報し、Web パネルに表示し、周期を設定すれば公開します。常にシミュレーションと表示されます。サインインした管理者は、このシミュレーションを Web パネルでもオン・オフできます。ノードのWebパネルは、設定を分野ごと（ノードとネットワーク、パネルと更新、ノードにある場合はネットワーク音声と送信機の出力）にまとめ、項目名は8言語で、オン・オフする項目はすべて一覧から選びます。PCで確認したもので、基板では未確認です。

## プロジェクトの状況

🟢 完了・検証済み · 🟡 既知の制限付きで動作 · 🟠 一部のみ、または未検証 · 🔴 未対応

| 項目 | 状態 | 意味 |
|---|---|---|
| ソフトウェア | 🟠 | 一部実装済み。最初の部品はありますが、その他の予定機能は未実装です。 |
| テスト | 🟠 | PC上で作成したデータによる自動テスト。実機は使っていません。 |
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

**NEXUSWAVE** は独立したリポジトリで構成されています。それぞれに固有のバージョン、テスト、README があります。全体は次のとおりです。

* **[NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)** - NEXUSWAVEのドキュメント、ブランド、README生成ツール
* **[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE)** - NEXUSWAVEの共有コントラクト、モデル、スキーマ
* **[NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)** - NEXUSWAVEのバージョン管理されたHTTP、WebSocket、MQTTの契約
* **[NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK)** - NEXUSWAVE APIのクライアントライブラリ
* **[NEXUSWAVE-TEST](https://github.com/JuanenRac/NEXUSWAVE-TEST)** - NEXUSWAVEのシミュレーター、適合ベクトル、試験ベンチ
* **[NEXUSWAVE-AUDIO-DSP](https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP)** - 再利用可能なDSPアルゴリズムとMPX・RDSエンジン
* **[NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE)** - NEXUSWAVEノード共通の組み込みソフトウェア
* **[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX)** - IP音声からステレオMPXとRDSへ
* **[NEXUSWAVE-NODE-RDS](https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS)** - RDS生成ノード
* **[NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR)** - 音声処理と音源冗長化のノード
* **NEXUSWAVE-NODE-MONITOR** (このリポジトリ) - 音声・MPX・RDSのモニター兼アナライザー
* **[NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL)** - 送信機のテレメトリ、アラーム、権限付き制御
* **[NEXUSWAVE-SERVER](https://github.com/JuanenRac/NEXUSWAVE-SERVER)** - NEXUSWAVEのAPIサーバー
* **[NEXUSWAVE-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-NETWORK)** - 転送、検出、安全な通信
* **[NEXUSWAVE-MONITORING](https://github.com/JuanenRac/NEXUSWAVE-MONITORING)** - サーバーのテレメトリ・アラームサービス
* **[NEXUSWAVE-UI](https://github.com/JuanenRac/NEXUSWAVE-UI)** - 共有Webコンポーネントとデザイン規則
* **[NEXUSWAVE-STUDIO](https://github.com/JuanenRac/NEXUSWAVE-STUDIO)** - NEXUSWAVEのWebコンソール
* **[NEXUSWAVE-HMI-LOCAL](https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL)** - 操作用のローカルタッチスクリーン
* **[NEXUSWAVE-HARDWARE](https://github.com/JuanenRac/NEXUSWAVE-HARDWARE)** - 電子回路、機構、アナログMPX系
* **[NEXUSWAVE-TOOLS](https://github.com/JuanenRac/NEXUSWAVE-TOOLS)** - 試験・診断・保守のユーティリティ
* **[NEXUSWAVE-UPDATER](https://github.com/JuanenRac/NEXUSWAVE-UPDATER)** - コンピューターで NEXUSWAVE を導入・更新
* **[NEXUSWAVE-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-ANDROID)** - Androidでの遠隔操作と監視
* **[NEXUSWAVE-IOS](https://github.com/JuanenRac/NEXUSWAVE-IOS)** - iPhone での遠隔操作と監視
* **[NEXUSWAVE-WATCH-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-WATCH-ANDROID)** - Wear OSウォッチでの状態とアラーム

## 👤 作者

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## ライセンス

GPL-3.0-or-later。[LICENSE](LICENSE)を参照。第三者のコードを再利用する前にライセンスを確認してください。
