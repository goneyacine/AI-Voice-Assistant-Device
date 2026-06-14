# Intelligent Voice Assistant — ESP32

University mini project for my Industrial Electronics degree (2025/2026). The idea was to build a voice assistant that runs locally on an ESP32 — no cloud, no subscription, just a microcontroller talking to a local AI model on a computer.

---

![Full system overview](images/full_system.jpg)
*Full system — ESP32, TFT screen, TTP223 touch sensors and INMP441 microphone on breadboard*

---

## What it does

You press a touch sensor and speak. The ESP32 records your voice, sends it over Wi-Fi to a Python server running on a PC, which transcribes it using Whisper and feeds it to a local AI model (Phi-3 Mini via Ollama). The response gets streamed back to a small TFT screen on the device, character by character. There's also a buzzer that makes a typing sound while the text appears.

On top of the voice assistant, the device also shows the current time (synced via NTP), live weather data from Open-Meteo, and has a chronometer you can start and stop with your voice or the touch sensor.

---

## Hardware used

![ESP32 board](images/esp32.jpg)
*ESP32-WROOM-32 — the main microcontroller*

- ESP32-WROOM-32
- INMP441 microphone (I2S)
- TTP223 capacitive touch sensor
- 1.8" TFT screen (128×160)
- Buzzer

![Touch sensors](images/touch_sensors.jpg)
*TTP223 capacitive touch sensors used to trigger start and stop recording*

![INMP441 microphone](images/microphone.jpg)
*INMP441 microphone connected via I2S*

![TFT screen](images/tft_screen.jpg)
*1.8" TFT color screen displaying user messages and AI responses*

## Software used

- Python server
- OpenAI Whisper (speech to text)
- Ollama + Phi-3 Mini (AI model)
- Open-Meteo API (weather)
- NTP (time sync)

---

## How it works

```
Voice → INMP441 → ESP32 → Wi-Fi (port 5001) → Python server
→ Whisper → Phi-3 Mini → streaming response → Wi-Fi (port 5003) → TFT display
```

---

**Yacine Betouche** — Industrial Electronics, 2025/2026
