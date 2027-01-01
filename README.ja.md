# ESP-SDR for M5Stack, LILYGO and ATS-mini

[English](README.md) | 日本語

M5Stack・LILYGO・ATS-miniの内蔵ESP32を使い、スペクトラムとウォーターフォールを本体の画面に表示します。外付けSDR機器やPCを接続せず、単体で動作します。

[ESPARGOS/esp-sdr](https://github.com/ESPARGOS/esp-sdr)をベースに、各機種の画面と操作部で動作するようにした派生版です。ファームウェアのビルドと書き込みにはPCが必要ですが、書き込み後は本体だけで使えます。

## 特徴

- 本体画面にスペクトラムとスクロール式ウォーターフォールを表示。
- 周波数、表示スパン、FFTサイズ、平均化、ゲインを本体で操作。
- M5Stack・LILYGO・ATS-mini向けのプロファイルを用意。
- WaveShare ESP32-S3 Touch AMOLED 2.06インチにも対応。
- ESP-SDRのUSB/UARTプロトコルを使ったPC接続にも対応し、I/Q取得やスペクトラム表示が可能。
- ESP32・ESP32-S3プロファイルで256〜4096点のFFTに対応。

## はじめに

1. 下の一覧で機種と実機での動作確認状況を確認します。
2. 下のWeb Flasherで対応するリリース版を書き込むか、ローカルでビルドする場合は[ビルド環境ガイド](docs/build-setup.ja.md)に従ってGit・Python・指定ESP-IDFを準備します。
3. 機種別ガイドで操作方法、ハードウェア固有の注意、ローカルビルドのコマンドを確認します。

ローカルビルドで必要なESP-IDFのリビジョンは
[firmware-targets.json](firmware-targets.json)に記載しています。
ビルド方法と機種ごとの操作説明は、それぞれのガイドを参照してください。

単体起動時は中心周波数2440 MHz、周波数ステップ10 MHz、スパン80 MHz、FFT 1024点、
平均化16回です。M5Stack機種はソフトウェアAGCで起動します。
共通するメニューと表示設定は[M5Stack機種別ガイド](docs/m5stack.md#standalone-operation)を参照してください。

## Web Flasherで書き込む

PCのWeb SerialまたはWebUSBに対応したブラウザーで[ESP-SDR Web Flasher](https://espargos.net/espsdr/app/flash.html)を開きます。ファームウェアをビルドしなくても、選んだプロファイルをダウンロードして書き込めます。

1. データ通信対応のUSBケーブルで本体をPCに接続します。シリアルモニターなど、ポートを使用しているアプリは閉じてください。
2. インストーラーで **Connect via WebSerial** を押し、本体のシリアルポートを選びます。チップが検出され、対応するプロファイルが候補に表示されます。
3. 使用する機種のプロファイルを選び、**Install ESP-SDR firmware** を押します。
4. 接続できない場合は、本体の **BOOT** ボタンを押したまま接続して再試行します。機種によって起動手順が異なるため、必要に応じて機種別ガイドを確認してください。

書き込み時に既存のファームウェアとパーティションテーブルが置き換わります。機種のプロファイルが一覧にない場合や開発用ビルドが必要な場合は、機種別ガイドのローカルビルド・書き込み手順を使ってください。

## 対応機種

M5Stack BASIC・Core2・Cardputer通常版K132・Cardputer ADV・M5StickC Plus2・LILYGO T-Embed SI4732／CC1101に加え、WaveShare ESP32-S3-Touch-AMOLED-2.06も実機で動作確認済みです。WaveShareは起動、AMOLED表示、タッチ操作、時計画面とRTC日時設定を確認しています。それ以外のプロファイルは未確認です。

| 画面サイズ・向き | デバイス（プロファイル） | 実機確認 |
| --- | --- | --- |
| 320 × 240、横 | [M5Stack BASIC](docs/m5stack.md#m5stack-basic) (`m5stack-basic`)、[Core2](docs/m5stack.md#core2) (`m5stack-core2`)、[CoreS3](docs/m5stack.md#additional-m5stack-devices) (`m5stack-cores3`)、[LILYGO T-Deck／Plus](docs/lilygo.md) (`lilygo-t-deck`) | BASIC・Core2は確認済み。CoreS3・T-Deckは未確認 |
| 240 × 135、横 | [Cardputer K132／ADV](docs/m5stack.md#cardputer-k132) (`m5stack-cardputer`, `m5stack-cardputer-adv`)、[DinMeter](docs/m5stack.md#additional-m5stack-devices) (`m5stack-din-meter`) | Cardputerは確認済み。DinMeterは未確認 |
| 135 × 240、縦 | [M5StickC Plus](docs/m5stack.md#additional-m5stack-devices) (`m5stickc-plus`)、[Plus2](docs/m5stack.md#m5stickc-plus2) (`m5stickc-plus2`)、[StickS3](docs/m5stack.md#additional-m5stack-devices) (`m5sticks3`) | Plus2は確認済み。Plus・StickS3は未確認 |
| 80 × 160、縦 | [M5StickC](docs/m5stack.md#additional-m5stack-devices) (`m5stickc`) | 未確認 |
| 320 × 170、横 | [LILYGO T-Embed SI4732／CC1101／CC1101 Plus](docs/lilygo.md) (`lilygo-t-embed-si4732`, `lilygo-t-embed-cc1101`, `lilygo-t-embed-cc1101-plus`)、[ATS-mini](docs/ats-mini.md) (`ats-mini`) | T-Embed SI4732・CC1101は確認済み。CC1101 Plus・ATS-miniは未確認 |
| 480 × 222、横 | [LILYGO T-Display S3 Pro](docs/lilygo.md) (`lilygo-t-display-s3-pro`)、[T-LoRa Pager](docs/lilygo.md) (`lilygo-t-pager`) | 未確認 |
| 240 × 240、タッチ | [LILYGO T-Watch S3](docs/lilygo.md) (`lilygo-t-watch-s3`) | 未確認 |
| 410 × 502、縦、AMOLEDタッチ | [WaveShare ESP32-S3-Touch-AMOLED-2.06](docs/waveshare.md) (`waveshare-amoled-206`) | 表示・タッチ・時計/RTCを確認済み |
| 240 × 240、タッチ | [LILYGO T-Watch 2020 V1／V2／V3](docs/lilygo.md) (`lilygo-t-watch-2020-v1`、`lilygo-t-watch-2020-v2`、`lilygo-t-watch-2020-v3`) | V3は確認済み、V1／V2は未確認 |
| 240 × 320、縦、電子ペーパー | [LILYGO T-Deck Pro V1.0／V1.1](docs/lilygo.md) (`lilygo-t-deck-pro`, `lilygo-t-deck-pro-v11`) | 未確認 |
| 600 × 400、横、カラー電子ペーパー | [M5Stack PaperColor](docs/m5stack.md#additional-m5stack-devices) (`m5stack-paper-color`)、描画座標は300 × 200 | 未確認 |
| 960 × 540、横、白黒電子ペーパー | [M5Stack PaperS3](docs/m5stack.md#additional-m5stack-devices) (`m5stack-papers3`)、描画座標は480 × 270 | 未確認 |

## 機種別ガイド

- [M5Stack機種別ガイド](docs/m5stack.md)
- [LILYGO機種](docs/lilygo.md)
- [WaveShare ESP32-S3 Touch AMOLED 2.06](docs/waveshare.md)
- [ATS-mini](docs/ats-mini.md)

T-Deck Proは白黒電子ペーパーのため、画面更新が低速です。LILYGO機種はESP32またはESP32-S3の内蔵無線回路で受信します。詳しくは[LILYGOガイド](docs/lilygo.md)を参照してください。Tab5は今回は未対応です。画面・アプリ側のESP32-P4用受信処理がなく、内蔵ESP32-C6には専用受信ファームウェアとP4へのデータ転送経路が必要です。

## 動作画面

### M5Stack BASIC

![M5Stack BASICのスペクトラム・ウォーターフォール表示](docs/m5stack-basic-screen.png)

### Cardputer ADV

![Cardputer ADVのスペクトラム・ウォーターフォール表示](docs/cardputer-adv-screen.png)

### M5StickC Plus2

![M5StickC Plus2のスペクトラム・ウォーターフォール表示](docs/m5stickc-plus2-screen.png)

## 受信・表示の制限

- 主な受信帯域は**2.4 GHz付近**です。実験的に約1.85 GHzまで設定できますが、100〜6000 MHzの設定範囲全体で受信できるわけではありません。[受信設定](docs/rx-controls.md)を参照してください。
- 本体画面は間隔を空けたスナップショット受信を使います。
- 表示レベルは符号付き整数dBFS（1 dB単位）で、アンテナ入力電力をdBmで校正した値ではありません。
- 受信専用ファームウェアです。スペクトラム表示とI/Q取得に対応しますが、音声復調は行いません。

## ドキュメント一覧

機種別ガイド、ビルド環境、受信処理、シリアルプロトコル、実装説明は[ドキュメント一覧](docs/README.md)から目的別に探せます。

## 上流プロジェクトと謝辞

無線サンプル取得機構とESP-SDRの基本ファームウェアは[ESPARGOS/esp-sdr](https://github.com/ESPARGOS/esp-sdr)に由来します。この派生版ではM5Stack・LILYGO・ATS-miniの画面表示と操作に重点を置いています。[上流リポジトリ](https://github.com/ESPARGOS/esp-sdr)と[プロジェクト概要](https://espargos.net/espsdr/)も参照してください。

上流の貢献者である[Florian Euchner](https://github.com/Jeija)、[Zoltan Doczi](https://github.com/zodoczi)、[14sea](https://github.com/14sea)、および低周波チューニングの検討に役立つ情報を公開した[h0m3us3r](https://github.com/h0m3us3r/eSpDR)に感謝します。

## ライセンス

ESP-SDRは**GPL-3.0-or-later**で公開しています。[LICENSE](LICENSE)を参照してください。改変版を配布する場合は、GPLに従ってソースコードも公開する必要があります。

サードパーティーのコードには個別のライセンスが適用されます。ESP-IDF由来のApache-2.0コードはplatform/esp32s2/esp_usb_cdc_rom_console/、[ESP-DSP](components/esp-dsp/LICENSE)、および同コンポーネント由来のFFTカーネルはmain/targets/esp32s3/s3_fft_rnd.Sとmain/targets/esp32s31/burst/s31_fft_rnd.Sにあります。
