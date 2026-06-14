import socket
import wave
import whisper
import ollama
import os
import wave
import numpy as np
HOST = "0.0.0.0"

MIC_PORT = 5001
TEXT_PORT = 5003

def fix_audio(path):
    wf = wave.open(path, "rb")

    frames = wf.readframes(wf.getnframes())
    audio = np.frombuffer(frames, dtype=np.int16)

    # normalize
    audio = audio.astype(np.float32)
    audio = audio / 32768.0

    # save clean file
    cleaned = (audio * 32767).astype(np.int16)

    wf.close()

    wf2 = wave.open("clean.wav", "wb")
    wf2.setnchannels(1)
    wf2.setsampwidth(2)
    wf2.setframerate(32000)
    wf2.writeframes(cleaned.tobytes())
    wf2.close()

    return "clean.wav"

os.environ["PATH"] += os.pathsep + r"C:\\Users\\TMAX27\\AppData\\Local\\Microsoft\WinGet\\Packages\\Gyan.FFmpeg_Microsoft.Winget.Source_8wekyb3d8bbwe\\ffmpeg-8.1.1-full_build\bin"
print("Loading Whisper model...")
whisper_model = whisper.load_model("base")
print("Whisper ready")

mic_server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
mic_server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
mic_server.bind((HOST, MIC_PORT))
mic_server.listen(5)

text_server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
text_server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
text_server.bind((HOST, TEXT_PORT))
text_server.listen(5)

print("Waiting for ESP32 microphone connection...")

while True:

    mic_conn, addr = mic_server.accept()
    print("\nMIC connected:", addr)

    wav = wave.open("recording.wav", "wb")
    wav.setnchannels(1)
    wav.setsampwidth(2)
    wav.setframerate(32000)

    try:
        while True:
            data = mic_conn.recv(4096)

            if not data:
                print("MIC disconnected")
                break

            wav.writeframes(data)

    except Exception as e:
        print("MIC error:", e)

    finally:
        wav.close()
        mic_conn.close()

    print("Saved recording.wav")
    try:
     text_conn, addr = text_server.accept()
 
     file = fix_audio("recording.wav")
     result = whisper_model.transcribe(file)
 
     user_text = result["text"].strip()
     text_conn.send(b"U:")
     payload = user_text + "\n"
     text_conn.send(payload.encode("utf-8"))
     response = ollama.chat(
     model="phi3:mini",
     messages=[
         {"role": "user", "content": user_text}
     ],
     stream=True
) 
     text_conn.send(b"A:")
     
     for chunk in response:
         token = chunk["message"]["content"]
     
         text_conn.send(token.encode("utf-8"))
     
     text_conn.send(b"\n<END>\n")
    except Exception as e:
        print("Error:", e)
