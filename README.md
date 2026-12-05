<div align="center">

<a href="https://github.com/duino-coin/duino-coin">
  <img src="https://raw.githubusercontent.com/duino-coin/duino-coin/master/Resources/ducobanner.png" alt="Duino-Coin banner" width="820">
</a>

<br>

<img src="https://raw.githubusercontent.com/duino-coin/duino-coin/master/Resources/duco.png" alt="DUCO mascot and coin" width="150">

# ᕲ BBC micro:bit v1.5 Duino-Coin Miner

### A tiny board, a ground-up firmware, and every last drop of Cortex-M0 performance.

[![Hardware](https://img.shields.io/badge/hardware-micro%3Abit%20v1.5-f5a623?style=for-the-badge)](https://microbit.org/)
[![MCU](https://img.shields.io/badge/MCU-nRF51822-ef5350?style=for-the-badge)](#hardware)
[![CPU](https://img.shields.io/badge/CPU-ARM%20Cortex--M0-ff7043?style=for-the-badge)](#hardware)
[![Miner](https://img.shields.io/badge/miner-Official%20AVR%204.3-fab005?style=for-the-badge)](https://github.com/duino-coin/duino-coin)
[![Hashrate](https://img.shields.io/badge/tested-1.55%20kH%2Fs-00c853?style=for-the-badge)](#benchmark)
[![Rejected](https://img.shields.io/badge/rejected-0-00c853?style=for-the-badge)](#benchmark)

**Works with the unmodified Official Duino-Coin AVR Miner 4.3.**  
No custom PC-side miner is required.

[Download HEX](../../releases) · [Installation](#installation) · [Benchmark](#benchmark) · [Troubleshooting](#troubleshooting)

</div>

---

> [!IMPORTANT]
> This firmware targets the **BBC micro:bit v1.5** with the **Nordic nRF51822 ARM Cortex-M0**. It has not been tested on the micro:bit v2.

## ✨ Project status

The first successful physical hardware test achieved:

<div align="center">

| ⚡ Hashrate | ✅ Accepted | ❌ Rejected | 🎚️ Difficulty | 🔌 Serial |
|:--:|:--:|:--:|:--:|:--:|
| **~1.55 kH/s** | **47** | **0** | **333** | **115200 baud** |

<div align="center">

| Firmware stage | Hashrate | Accepted | Rejected | Acceptance rate | Result |
|---|---:|---:|---:|---:|---|
| Early unstable run | 472.06 H/s | 224 | 214 | 51.14% | Unstable |
| Short experimental run | 291.46 H/s | 2 | 0 | 100% | Sample too small |
| Later experimental run | 289.45 H/s | 13 | 3 | 81.25% | Unstable |
| Initial ground-up test | ~1.55 kH/s | 47 | 0 | 100% | Initial success |
| Intermediate stability test | ~1.59 kH/s | 355 | 0 | 100% | Stable |
| **Extended overnight test** | **1.54 kH/s** | **3,262** | **7** | **99.79%** | **Strong long-duration stability** |

## 🌙 Overnight stability test

The ground-up firmware was tested continuously overnight using the unmodified
Official Duino-Coin AVR Miner 4.3.

| Test parameter | Measured result |
|---|---:|
| Hardware | BBC micro:bit v1.5 |
| Host miner | Official AVR Miner 4.3 |
| Rig identifier | `microbit test` |
| Accepted shares | **3,262** |
| Rejected shares | **7** |
| Total submitted shares | **3,269** |
| Acceptance rate | **99.79%** |
| Rejection rate | **0.21%** |
| Reported hashrate | **1.54 kH/s** |
| Difficulty | **333** |
| Pool latency | **62 ms** |
| Pool | `rust-node-1` |
| Algorithm | `DUCO-S1` |
| Host-side modifications | **None** |

The overnight run completed 3,269 share submissions, with 3,262 accepted and
only 7 rejected. This corresponds to an acceptance rate of approximately
99.79%.

The internet connection available during the test was approximately 85 Mbps
download and 8 Mbps upload. The few rejected shares may have resulted from
temporary network congestion, latency variation, packet loss, pool timing, or
stale jobs.

Because no packet-level network trace was recorded, the exact cause of the
7 rejected shares cannot be confirmed. However, the low 0.21% rejection rate
across a full overnight run demonstrates strong real-world stability.

</div>


</div>

The test used the **unmodified Official AVR Miner 4.3**. This was the first successful hardware run, not a guarantee of identical long-term results. Hashrate and share acceptance may vary with difficulty, pool conditions, firmware build, and hardware.

## 🧠 Hardware

| Component | Specification |
|---|---|
| Board | BBC micro:bit v1.5 |
| MCU | Nordic nRF51822 |
| CPU core | ARM Cortex-M0 |
| Host connection | USB serial through the onboard interface controller |
| Serial rate | 115200 baud |
| Tested host miner | Official Duino-Coin AVR Miner 4.3 |

## 📦 Requirements

- BBC micro:bit v1.5
- Data-capable micro-USB cable
- [Official Duino-Coin AVR Miner 4.3](https://github.com/duino-coin/duino-coin)
- Windows, Linux, or another operating system supported by the official miner

## 🚀 Installation

1. Download the tested `.hex` file from the repository's **Releases** page or the [`Build`](./Build/) directory.
2. Connect the BBC micro:bit v1.5 with a data-capable micro-USB cable.
3. Copy the `.hex` file to the `MICROBIT` drive.
4. Wait until DAPLink finishes flashing the board.
5. Close PuTTY, Arduino Serial Monitor, and every other application using the serial port.
6. Start the **unmodified Official AVR Miner 4.3**.
7. Select the serial port assigned to the micro:bit.
8. Use **115200 baud**.

> [!TIP]
> If the miner cannot open the port, make sure no other serial program is holding it. Unplugging the board should be the last step, not the first.

## 📈 Benchmark

<div align="center">

| Firmware stage | Hashrate | Accepted | Rejected | Result |
|---|---:|---:|---:|---|
| Early unstable run | 472.06 H/s | 224 | 214 | Nearly 50% rejected |
| Short experimental run | 291.46 H/s | 2 | 0 | Sample too small |
| Later experimental run | 289.45 H/s | 13 | 3 | Unstable |
| **Ground-up rewrite** | **~1.55 kH/s** | **47** | **0** | **Initial successful test** |

</div>

Historical results came from separate firmware builds and pool conditions. The figures are useful development evidence, not controlled laboratory benchmarks.

## 🗺️ Development journey

```text
289–472 H/s
    │
    ├── 224 accepted / 214 rejected
    │
    ├── repeated protocol and startup failures
    │
    ├── patched versions stopped passing the board test
    │
    ├── old implementation retired
    │
    └── clean ground-up rewrite
              │
              └── ~1.55 kH/s • 47 accepted • 0 rejected
```

The early implementation could mine, but accumulated patches made the serial response handling and mining state increasingly difficult to trust. Instead of adding another fix on top, the firmware was rebuilt from zero around the behavior expected by the official miner.

> I’m dyslexic, so some of the tiny mistakes were exceptionally good at hiding from me. Unfortunately for them, I was also too stubborn to give up. 😄

The rewrite solved the rejected-share problem observed in the initial test and made it possible to use the available memory efficiently while squeezing substantially more performance from the nRF51822.

## 🔌 Compatibility

### Confirmed

- BBC micro:bit v1.5
- Nordic nRF51822
- Official Duino-Coin AVR Miner 4.3
- Unmodified host-side miner
- 115200 baud serial communication

### Not yet confirmed

- BBC micro:bit v2
- Other micro:bit revisions
- Other AVR Miner releases
- Long-duration operation across every pool and difficulty level

## 🛠️ Troubleshooting

<details>
<summary><strong>The miner cannot open the serial port</strong></summary>

- Close PuTTY and Arduino Serial Monitor.
- Check the port in Windows Device Manager or with your operating system's serial-device listing.
- Confirm that the USB cable carries data, not only power.
- Restart the miner after the board finishes flashing.

</details>

<details>
<summary><strong>“Board keeps responding improperly”</strong></summary>

- Confirm that the correct micro:bit v1.5 HEX was flashed.
- Confirm **115200 baud**.
- Wait for DAPLink to finish before starting the miner.
- Do not use a firmware build that prints debug or startup text on the mining serial connection.

</details>

<details>
<summary><strong>Rejected shares appear</strong></summary>

- Record the full Official AVR Miner console output.
- Note the firmware version, difficulty, pool, hashrate, accepted count, and rejected count.
- Test with the exact release HEX before rebuilding locally.
- Open an issue with reproducible results rather than only a screenshot.

</details>

## 🙏 Acknowledgements

Special thanks to **Eisberg** for personally offering to review the code and help identify the rejected-share problem. The original issue appeared to involve response handling, but the final solution was a clean ground-up rewrite.

Thanks to the **Duino-Coin contributors and community** for the official miner, protocol, documentation, and project resources.

## ⚖️ Disclaimer

This is an experimental community project. Hashrate, difficulty, latency, and share acceptance can vary. The initial result does not guarantee identical performance or long-term stability on every device.

Duino-Coin, DUCO, BBC micro:bit, Nordic Semiconductor, and ARM are names or marks belonging to their respective owners. This repository is not presented as an official Duino-Coin or Micro:bit Educational Foundation release.

---

<div align="center">

<img src="https://raw.githubusercontent.com/duino-coin/duino-coin/master/Resources/duco_200x200.png" alt="DUCO coin mascot" width="90">

### Built for a tiny board. Powered by stubbornness. ᕲ

If this project helped you, consider starring the repository and sharing a verified hardware result.

</div>
