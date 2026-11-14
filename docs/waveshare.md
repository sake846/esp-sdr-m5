# Waveshare ESP32-S3 Touch AMOLED 2.06

The `waveshare-amoled-206` profile runs the standalone ESP-SDR spectrum and waterfall display on the Waveshare ESP32-S3-Touch-AMOLED-2.06 watch development board. It uses the ESP32-S3 radio; its 410 × 502 CO5300 AMOLED is driven over QSPI, and FT3168 touch input controls the display.

The board has 32 MB flash and 8 MB octal PSRAM. The profile keeps the display history in PSRAM and the RF capture buffers in internal SRAM. The onboard PCF85063 RTC supplies the watch face time and date; the audio codec, SD card and IMU are unused.

## Hardware verification

Verified on a physical Waveshare ESP32-S3-Touch-AMOLED-2.06 (S3 variant): firmware boot, AMOLED rendering, touch controls, watch face and RTC date/time setting.

## Build and flash

Use the pinned ESP-IDF setup in the [build setup guide](build-setup.md). From the repository root:

```sh
idf.py -B build-waveshare-amoled-206 -DIDF_TARGET=esp32s3 \
  -DSDKCONFIG=build-waveshare-amoled-206/sdkconfig \
  -DSDKCONFIG_DEFAULTS=sdkconfig.defaults.waveshare-amoled-206 \
  -DESP_SDR_WAVESHARE_AMOLED_206=ON build
idf.py -B build-waveshare-amoled-206 -p PORT flash
```

Replace `PORT` with the board's USB serial port. The ready-to-flash release profile is also available through `tools/build_firmware.py --profile waveshare-amoled-206`.

## Controls

Touch the left, center or right third of the screen to decrease, advance or increase the selected value. A long center press returns to tuning. The menu closes after five seconds without input. Connect over native USB Serial/JTAG for the ESP-SDR serial protocol.

Swipe right to open the watch face and swipe left to return to the spectrum. The watch display sleeps after five seconds and wakes on touch. Touch `SET` at the lower right to edit the RTC; use the lower left, center and right controls to decrease, advance and increase fields, then touch `SAVE` in the upper right. The upper-left control cancels.

## WaveShare ESP32-S3 Touch AMOLED 2.06

`waveshare-amoled-206`プロファイルは、WaveShare ESP32-S3-Touch-AMOLED-2.06でスペクトラムとウォーターフォールを表示します。ESP32-S3内蔵の無線回路で受信し、410 × 502のCO5300 AMOLEDをQSPI、FT3168タッチパネルを操作に使います。

フラッシュは32 MB、PSRAMは8 MBのOctalです。画面履歴をPSRAMに置き、受信バッファは内蔵SRAMに確保します。内蔵PCF85063 RTCを時計画面の日付・時刻に使います。オーディオ、SDカード、IMUは使用しません。

## 実機確認

WaveShare ESP32-S3-Touch-AMOLED-2.06のS3版で、ファームウェア起動、AMOLED描画、タッチ操作、時計画面、RTC日時設定を確認済みです。

## ビルド・書き込み

[ビルド環境ガイド](build-setup.ja.md)で指定リビジョンのESP-IDFを有効化し、リポジトリのルートで実行します。

```sh
idf.py -B build-waveshare-amoled-206 -DIDF_TARGET=esp32s3 \
  -DSDKCONFIG=build-waveshare-amoled-206/sdkconfig \
  -DSDKCONFIG_DEFAULTS=sdkconfig.defaults.waveshare-amoled-206 \
  -DESP_SDR_WAVESHARE_AMOLED_206=ON build
idf.py -B build-waveshare-amoled-206 -p PORT flash
```

`PORT`はUSBシリアルポート名に置き換えてください。`tools/build_firmware.py --profile waveshare-amoled-206`でも配布用プロファイルをビルドできます。

## 操作

画面の左・中央・右をタッチすると、選択値を下げる・メニューを進める・上げる操作になります。中央を長押しすると周波数操作に戻り、5秒間操作しないとメニューを閉じます。ESP-SDRのシリアル通信にはネイティブUSB Serial/JTAGを使います。

右へスワイプすると時計画面、左へスワイプすると受信画面に戻ります。時計画面は5秒後に消灯し、タッチで再点灯します。右下の`SET`をタッチするとRTCの日付・時刻を編集できます。下の左・中央・右で値を減らす・項目を進める・値を増やし、右上の`SAVE`で保存します。左上で編集を取り消します。
