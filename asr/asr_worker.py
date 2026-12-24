#!/usr/bin/env python3
"""Local ASR worker for ObjectLabel.

Prefers NVIDIA Parakeet TDT 0.6B v2 int8 through sherpa-onnx, then
faster-whisper small.en. Records the default microphone and returns
recognized English over 127.0.0.1. The GTA ASI talks to this process; it
never loads Python or the model inside the game.
"""

from __future__ import annotations

import argparse
import os
import socket
import sys
import threading
import time
import traceback
from pathlib import Path

ROOT = Path(__file__).resolve().parent
MODELS = ROOT / "models"
LOG = ROOT / "asr_worker.log"
HOST = "127.0.0.1"
PORT = 17831
SAMPLE_RATE = 16000
MAX_SECONDS = 12.0
MIN_SECONDS = 0.25
SILENCE_RMS = 0.004

_model = None
_model_name = ""
_engine = ""
_requested = os.environ.get("OBJECTLABEL_ASR_ENGINE", "auto").strip().lower() or "auto"
_deepgram_key = ""
_model_error = ""
_busy = threading.Lock()
PARAKEET_DIR = MODELS / "sherpa-onnx-nemo-parakeet-tdt-0.6b-v2-int8"
PARAKEET_FILES = (
    "encoder.int8.onnx",
    "decoder.int8.onnx",
    "joiner.int8.onnx",
    "tokens.txt",
)
SENSE_DIR = MODELS / "sherpa-onnx-sense-voice-zh-en-ja-ko-yue-int8-2024-07-17"
SENSE_FILES = ("model.int8.onnx", "tokens.txt")
SENSE_ARCHIVE = (
    "https://github.com/k2-fsa/sherpa-onnx/releases/download/asr-models/"
    "sherpa-onnx-sense-voice-zh-en-ja-ko-yue-int8-2024-07-17.tar.bz2"
)


def log(line: str) -> None:
    stamp = time.strftime("%Y-%m-%d %H:%M:%S")
    text = f"{stamp} {line}"
    print(text, flush=True)
    try:
        with LOG.open("a", encoding="utf-8") as out:
            out.write(text + "\n")
    except OSError:
        pass


def prepare_env() -> None:
    MODELS.mkdir(parents=True, exist_ok=True)
    os.environ.setdefault("HF_HOME", str(MODELS / "hf"))
    os.environ.setdefault("HUGGINGFACE_HUB_CACHE", str(MODELS / "hf" / "hub"))
    os.environ.setdefault("HF_HUB_DISABLE_TELEMETRY", "1")
    # Official Hub is tried first. setup.bat can set HF_ENDPOINT to a mirror.
    if not os.environ.get("HF_ENDPOINT"):
        os.environ["HF_ENDPOINT"] = "https://huggingface.co"


def preferred_models() -> list[str]:
    requested = os.environ.get("OBJECTLABEL_ASR_MODEL", "small.en").strip() or "small.en"
    names = [requested]
    if "small.en" not in names:
        names.append("small.en")
    return names


def parakeet_ready() -> bool:
    return all((PARAKEET_DIR / name).is_file() for name in PARAKEET_FILES)


def download_file(url: str, dest: Path) -> None:
    import urllib.request

    dest.parent.mkdir(parents=True, exist_ok=True)
    tmp = dest.with_suffix(dest.suffix + ".part")
    log("downloading " + url)
    urllib.request.urlretrieve(url, tmp)
    tmp.replace(dest)


def ensure_parakeet() -> Path:
    if parakeet_ready():
        return PARAKEET_DIR
    MODELS.mkdir(parents=True, exist_ok=True)
    bases = [
        "https://huggingface.co/csukuangfj/sherpa-onnx-nemo-parakeet-tdt-0.6b-v2-int8/resolve/main/",
        "https://hf-mirror.com/csukuangfj/sherpa-onnx-nemo-parakeet-tdt-0.6b-v2-int8/resolve/main/",
    ]
    last_error = None
    for base in bases:
        try:
            for name in PARAKEET_FILES:
                dest = PARAKEET_DIR / name
                if not dest.is_file():
                    download_file(base + name, dest)
            if parakeet_ready():
                return PARAKEET_DIR
        except Exception as exc:  # noqa: BLE001
            last_error = exc
            log("parakeet download failed: " + str(exc))
    archive = MODELS / "sherpa-onnx-nemo-parakeet-tdt-0.6b-v2-int8.tar.bz2"
    try:
        if not archive.is_file():
            download_file(
                "https://github.com/k2-fsa/sherpa-onnx/releases/download/asr-models/"
                "sherpa-onnx-nemo-parakeet-tdt-0.6b-v2-int8.tar.bz2",
                archive,
            )
        import tarfile

        with tarfile.open(archive, "r:bz2") as tar:
            tar.extractall(MODELS)
        if parakeet_ready():
            return PARAKEET_DIR
    except Exception as exc:  # noqa: BLE001
        last_error = exc
        log("parakeet archive failed: " + str(exc))
    raise RuntimeError(str(last_error) if last_error else "parakeet model missing")


def load_parakeet():
    import sherpa_onnx

    model_dir = ensure_parakeet()
    threads = max(2, min(6, (os.cpu_count() or 4) // 2))
    log(f"loading parakeet-tdt-0.6b-v2 int8 with {threads} threads")
    return sherpa_onnx.OfflineRecognizer.from_transducer(
        encoder=str(model_dir / "encoder.int8.onnx"),
        decoder=str(model_dir / "decoder.int8.onnx"),
        joiner=str(model_dir / "joiner.int8.onnx"),
        tokens=str(model_dir / "tokens.txt"),
        num_threads=threads,
        model_type="nemo_transducer",
    )


def sense_ready() -> bool:
    return all((SENSE_DIR / name).is_file() for name in SENSE_FILES)


def ensure_sensevoice() -> Path:
    if sense_ready():
        return SENSE_DIR
    MODELS.mkdir(parents=True, exist_ok=True)
    archive = MODELS / "sherpa-onnx-sense-voice-zh-en-ja-ko-yue-int8-2024-07-17.tar.bz2"
    last_error = None
    try:
        if not archive.is_file():
            download_file(SENSE_ARCHIVE, archive)
        import tarfile

        with tarfile.open(archive, "r:bz2") as tar:
            tar.extractall(MODELS)
        if sense_ready():
            return SENSE_DIR
    except Exception as exc:  # noqa: BLE001
        last_error = exc
        log("sensevoice archive failed: " + str(exc))
    bases = [
        "https://huggingface.co/csukuangfj/sherpa-onnx-sense-voice-zh-en-ja-ko-yue-2024-07-17/resolve/main/",
        "https://hf-mirror.com/csukuangfj/sherpa-onnx-sense-voice-zh-en-ja-ko-yue-2024-07-17/resolve/main/",
    ]
    for base in bases:
        try:
            for name in SENSE_FILES:
                dest = SENSE_DIR / name
                if dest.is_file():
                    continue
                remote = "model.int8.onnx" if name == "model.int8.onnx" else name
                download_file(base + remote, dest)
            if sense_ready():
                return SENSE_DIR
        except Exception as exc:  # noqa: BLE001
            last_error = exc
            log("sensevoice download failed: " + str(exc))
    raise RuntimeError(str(last_error) if last_error else "sensevoice model missing")


def load_sensevoice():
    import sherpa_onnx

    model_dir = ensure_sensevoice()
    threads = max(2, min(6, (os.cpu_count() or 4) // 2))
    log(f"loading SenseVoiceSmall int8 with {threads} threads")
    return sherpa_onnx.OfflineRecognizer.from_sense_voice(
        model=str(model_dir / "model.int8.onnx"),
        tokens=str(model_dir / "tokens.txt"),
        num_threads=threads,
        language="en",
        use_itn=False,
    )


def load_whisper():
    from faster_whisper import WhisperModel

    last_error = None
    for name in preferred_models():
        try:
            log(f"loading {name} on CPU int8")
            model = WhisperModel(
                name,
                device="cpu",
                compute_type="int8",
                download_root=str(MODELS),
            )
            log("model ready: " + name)
            return model, name
        except Exception as exc:  # noqa: BLE001
            last_error = exc
            log(f"{name} failed: {exc}")
    raise RuntimeError(str(last_error) if last_error else "no whisper model")


def read_key_file(path: Path) -> str:
    try:
        for line in path.read_text(encoding="utf-8").splitlines():
            text = line.strip()
            if text and not text.startswith("#"):
                return text
    except OSError:
        return ""
    return ""


def deepgram_key() -> str:
    if _deepgram_key:
        return _deepgram_key
    env = os.environ.get("DEEPGRAM_API_KEY", "").strip()
    if env:
        return env
    for path in (ROOT / "deepgram.key", ROOT.parent / "ObjectLabel.deepgram.txt"):
        key = read_key_file(path)
        if key:
            return key
    return ""


def load_deepgram():
    key = deepgram_key()
    if not key:
        raise RuntimeError("缺少 Deepgram API key。写到 ObjectLabel.deepgram.txt，或设置 DEEPGRAM_API_KEY")
    log("deepgram nova-3 ready")
    return {"key": key}


def samples_to_wav(samples) -> bytes:
    import io
    import wave

    import numpy as np

    pcm = np.clip(np.asarray(samples, dtype=np.float32).reshape(-1), -1.0, 1.0)
    pcm = (pcm * 32767.0).astype(np.int16)
    buf = io.BytesIO()
    with wave.open(buf, "wb") as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(SAMPLE_RATE)
        wav.writeframes(pcm.tobytes())
    return buf.getvalue()


def transcribe_deepgram(samples) -> str:
    from deepgram import DeepgramClient

    key = deepgram_key()
    if not key:
        raise RuntimeError("缺少 Deepgram API key")
    deepgram = DeepgramClient(api_key=key)
    response = deepgram.listen.v1.media.transcribe_file(
        request=samples_to_wav(samples),
        model="nova-3",
        language="en",
    )
    transcript = response.results.channels[0].alternatives[0].transcript
    return clean_text(str(transcript or ""))


QWEN_ID = "Qwen/Qwen3-ASR-0.6B-hf"
QWEN_DIR = MODELS / "Qwen3-ASR-0.6B-hf"


def load_qwen3():
    import torch
    from transformers import AutoModelForMultimodalLM, AutoProcessor

    prepare_env()
    source = str(QWEN_DIR) if (QWEN_DIR / "config.json").is_file() else QWEN_ID
    log("loading " + source + " on CPU")
    cache = str(MODELS / "hf")
    processor = AutoProcessor.from_pretrained(source, cache_dir=cache)
    model = AutoModelForMultimodalLM.from_pretrained(
        source,
        cache_dir=cache,
        dtype=torch.float32,
    )
    model.to("cpu")
    model.eval()
    if source == QWEN_ID:
        QWEN_DIR.mkdir(parents=True, exist_ok=True)
        processor.save_pretrained(QWEN_DIR)
        model.save_pretrained(QWEN_DIR)
    log("model ready: qwen3-asr-0.6b")
    return processor, model


def transcribe_qwen3(samples) -> str:
    import numpy as np
    import torch

    processor, model = _model
    audio = np.asarray(samples, dtype=np.float32).reshape(-1)
    kwargs = {"audio": audio, "sampling_rate": SAMPLE_RATE}
    try:
        inputs = processor.apply_transcription_request(language="English", **kwargs)
    except TypeError:
        inputs = processor.apply_transcription_request(**kwargs)
    inputs = inputs.to(model.device, model.dtype)
    with torch.inference_mode():
        output_ids = model.generate(**inputs, max_new_tokens=64)
    generated = output_ids[:, inputs["input_ids"].shape[1] :]
    text = processor.decode(generated, return_format="transcription_only")[0]
    return clean_text(str(text or ""))


def load_model():
    global _model, _model_name, _engine, _model_error
    if _model is not None:
        return _model
    prepare_env()
    requested = _requested or "auto"
    if requested == "deepgram":
        _model = load_deepgram()
        _engine = "deepgram"
        _model_name = "nova-3"
        _model_error = ""
        return _model
    if requested in {"auto", "parakeet"}:
        try:
            _model = load_parakeet()
            _engine = "parakeet"
            _model_name = "parakeet-tdt-0.6b-v2-int8"
            _model_error = ""
            log("model ready: " + _model_name)
            return _model
        except Exception as exc:  # noqa: BLE001
            log("parakeet unavailable: " + str(exc))
            if requested == "parakeet":
                raise
    if requested in {"auto", "sensevoice"}:
        try:
            _model = load_sensevoice()
            _engine = "sensevoice"
            _model_name = "sensevoice-small-int8"
            _model_error = ""
            log("model ready: " + _model_name)
            return _model
        except Exception as exc:  # noqa: BLE001
            log("sensevoice unavailable: " + str(exc))
            if requested == "sensevoice":
                raise
    if requested == "qwen3":
        _model = load_qwen3()
        _engine = "qwen3"
        _model_name = "qwen3-asr-0.6b"
        _model_error = ""
        return _model
    if requested == "whisper" or requested == "auto":
        _model, _model_name = load_whisper()
        _engine = "whisper"
        _model_error = ""
        return _model
    raise RuntimeError("unknown engine: " + requested)


def set_engine(name: str) -> None:
    global _requested, _model, _model_name, _engine
    want = (name or "auto").strip().lower() or "auto"
    if want in {"sense-voice", "sensevoicesmall", "sensevoice-small"}:
        want = "sensevoice"
    if want in {"nova-3", "nova3", "deepgram-nova-3"}:
        want = "deepgram"
    if want in {"qwen", "qwen3-asr", "qwen3asr"}:
        want = "qwen3"
    if want not in {"auto", "parakeet", "sensevoice", "qwen3", "whisper", "deepgram", "windows"}:
        want = "auto"
    if want == _requested and (_model is not None or want == "windows"):
        return
    _requested = want
    _model = None
    _model_name = ""
    _engine = "windows" if want == "windows" else ""
    if want != "windows":
        load_model()


def clean_text(text: str) -> str:
    kept = []
    space = False
    for ch in text.strip():
        if ch.isalnum() or ch in {"'", "-"}:
            kept.append(ch)
            space = False
        elif kept and not space:
            kept.append(" ")
            space = True
    out = "".join(kept).strip()
    return out


def prepare_audio(audio):
    import numpy as np

    samples = np.asarray(audio, dtype=np.float32).reshape(-1)
    if samples.size == 0:
        return samples
    samples = samples - float(np.mean(samples))
    peak = float(np.max(np.abs(samples)))
    if peak > 0.02:
        samples = samples * min(0.9 / peak, 8.0)
    frame = max(1, int(SAMPLE_RATE * 0.02))
    energy = []
    for start in range(0, samples.size, frame):
        chunk = samples[start : start + frame]
        energy.append(float(np.sqrt(np.mean(np.square(chunk)))) if chunk.size else 0.0)
    if energy:
        thresh = max(SILENCE_RMS, 0.35 * max(energy))
        voiced = [i for i, value in enumerate(energy) if value >= thresh]
        if voiced:
            pad = int(0.12 * SAMPLE_RATE)
            begin = max(0, voiced[0] * frame - pad)
            end = min(samples.size, (voiced[-1] + 1) * frame + pad)
            samples = samples[begin:end]
    min_keep = int(SAMPLE_RATE * MIN_SECONDS)
    if samples.size < min_keep:
        return samples
    target = max(samples.size, SAMPLE_RATE)
    if samples.size < target:
        pad = target - samples.size
        left = pad // 2
        samples = np.pad(samples, (left, pad - left))
    return samples.astype(np.float32)


def transcribe_audio(audio) -> str:
    import numpy as np

    samples = prepare_audio(audio)
    if samples.size < int(SAMPLE_RATE * MIN_SECONDS):
        return ""
    rms = float(np.sqrt(np.mean(np.square(samples))))
    if rms < SILENCE_RMS:
        return ""
    model = load_model()
    if _engine == "deepgram":
        return transcribe_deepgram(samples)
    if _engine == "qwen3":
        return transcribe_qwen3(samples)
    if _engine in {"parakeet", "sensevoice"}:
        stream = model.create_stream()
        stream.accept_waveform(SAMPLE_RATE, samples)
        model.decode_stream(stream)
        return clean_text(stream.result.text)
    segments, _info = model.transcribe(
        samples,
        language="en",
        beam_size=5,
        vad_filter=False,
        condition_on_previous_text=False,
        without_timestamps=True,
        temperature=0.0,
    )
    parts = [segment.text.strip() for segment in segments if segment.text.strip()]
    return clean_text(" ".join(parts))


class Recorder:
    def __init__(self) -> None:
        self._chunks: list = []
        self._stream = None
        self._lock = threading.Lock()

    def start(self) -> None:
        import sounddevice as sd

        self._chunks = []

        def callback(indata, _frames, _time, status) -> None:
            if status:
                log(f"mic status: {status}")
            with self._lock:
                if len(self._chunks) * (indata.shape[0] / SAMPLE_RATE) < MAX_SECONDS + 1:
                    self._chunks.append(indata.copy())

        self._stream = sd.InputStream(
            samplerate=SAMPLE_RATE,
            channels=1,
            dtype="float32",
            callback=callback,
        )
        self._stream.start()

    def stop(self):
        import numpy as np

        stream = self._stream
        self._stream = None
        if stream is not None:
            try:
                stream.stop()
                stream.close()
            except Exception as exc:  # noqa: BLE001
                log(f"mic close failed: {exc}")
        with self._lock:
            chunks = self._chunks
            self._chunks = []
        if not chunks:
            return np.zeros(0, dtype=np.float32)
        audio = np.concatenate(chunks, axis=0).reshape(-1)
        limit = int(SAMPLE_RATE * MAX_SECONDS)
        if audio.size > limit:
            audio = audio[:limit]
        return audio


def send_line(conn: socket.socket, line: str) -> None:
    conn.sendall((line.replace("\r", " ").replace("\n", " ") + "\n").encode("utf-8"))


def read_line(conn: socket.socket) -> str:
    buf = bytearray()
    while True:
        chunk = conn.recv(1)
        if not chunk:
            return ""
        if chunk == b"\n":
            break
        if chunk != b"\r":
            buf.extend(chunk)
        if len(buf) > 4096:
            break
    return buf.decode("utf-8", errors="replace").strip()


def handle(conn: socket.socket) -> None:
    recorder = Recorder()
    recording = False
    conn.settimeout(30.0)
    try:
        while True:
            line = read_line(conn)
            if not line:
                break
            cmd = line.split(" ", 1)[0].upper()
            if cmd == "PING":
                send_line(conn, "PONG")
            elif cmd == "KEY":
                global _deepgram_key
                _deepgram_key = line.split(" ", 1)[1].strip() if " " in line else ""
                send_line(conn, "OK")
            elif cmd == "ENGINE":
                want = line.split(" ", 1)[1] if " " in line else "auto"
                try:
                    set_engine(want)
                    send_line(conn, "OK " + (_engine or want))
                except Exception as exc:  # noqa: BLE001
                    log("engine switch failed: " + traceback.format_exc())
                    send_line(conn, "ERR 无法切换识别引擎：" + str(exc))
            elif cmd == "HELLO":
                if _model is None:
                    send_line(conn, "LOADING")
                    try:
                        load_model()
                    except Exception as exc:  # noqa: BLE001
                        send_line(conn, "ERR 模型加载失败：" + str(exc))
                        continue
                send_line(conn, "OK " + (_engine or "whisper") + " " + (_model_name or "ready"))
            elif cmd == "START":
                if recording:
                    send_line(conn, "ERR 已经在听")
                    continue
                try:
                    load_model()
                    recorder.start()
                    recording = True
                    send_line(conn, "READY")
                except Exception as exc:  # noqa: BLE001
                    recording = False
                    log("mic start failed: " + traceback.format_exc())
                    send_line(conn, "ERR 无法打开麦克风：" + str(exc))
            elif cmd == "STOP":
                if not recording:
                    send_line(conn, "EMPTY")
                    continue
                recording = False
                audio = recorder.stop()
                try:
                    text = transcribe_audio(audio)
                except Exception as exc:  # noqa: BLE001
                    log("transcribe failed: " + traceback.format_exc())
                    send_line(conn, "ERR 识别失败：" + str(exc))
                    continue
                if text:
                    log("heard: " + text)
                    send_line(conn, "TEXT " + text)
                else:
                    send_line(conn, "EMPTY")
            elif cmd == "CANCEL":
                if recording:
                    recording = False
                    recorder.stop()
                send_line(conn, "OK")
            elif cmd == "QUIT":
                send_line(conn, "OK")
                break
            else:
                send_line(conn, "ERR unknown command")
    except (TimeoutError, socket.timeout, ConnectionError, OSError) as exc:
        log(f"client ended: {exc}")
    finally:
        if recording:
            recorder.stop()
        try:
            conn.close()
        except OSError:
            pass


def serve(port: int) -> None:
    load_model()
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    if hasattr(socket, "SO_EXCLUSIVEADDRUSE"):
        sock.setsockopt(socket.SOL_SOCKET, socket.SO_EXCLUSIVEADDRUSE, 1)
    sock.bind((HOST, port))
    sock.listen(4)
    log(f"listening on {HOST}:{port}")
    while True:
        conn, addr = sock.accept()
        if addr[0] not in {"127.0.0.1", "::1"}:
            conn.close()
            continue
        if not _busy.acquire(blocking=False):
            try:
                send_line(conn, "ERR busy")
            finally:
                conn.close()
            continue
        try:
            handle(conn)
        finally:
            _busy.release()


def transcribe_wav(path: Path) -> str:
    import wave

    import numpy as np

    with wave.open(str(path), "rb") as wav:
        channels = wav.getnchannels()
        width = wav.getsampwidth()
        rate = wav.getframerate()
        frames = wav.readframes(wav.getnframes())
    if width != 2:
        raise RuntimeError("wav must be 16-bit PCM")
    audio = np.frombuffer(frames, dtype=np.int16).astype(np.float32) / 32768.0
    if channels > 1:
        audio = audio.reshape(-1, channels).mean(axis=1)
    if rate != SAMPLE_RATE and audio.size:
        duration = audio.size / float(rate)
        target = max(1, int(round(duration * SAMPLE_RATE)))
        old_x = np.linspace(0.0, 1.0, audio.size, endpoint=False)
        new_x = np.linspace(0.0, 1.0, target, endpoint=False)
        audio = np.interp(new_x, old_x, audio).astype(np.float32)
    return transcribe_audio(audio)


def main() -> int:
    parser = argparse.ArgumentParser(description="ObjectLabel faster-whisper worker")
    parser.add_argument("--download", action="store_true", help="download the ASR model and exit")
    parser.add_argument("--wav", type=Path, help="transcribe a wav file and exit")
    parser.add_argument("--port", type=int, default=PORT)
    args = parser.parse_args()
    try:
        if args.download:
            try:
                ensure_parakeet()
            except Exception as exc:  # noqa: BLE001
                log("parakeet download skipped: " + str(exc))
            try:
                ensure_sensevoice()
            except Exception as exc:  # noqa: BLE001
                log("sensevoice download skipped: " + str(exc))
            try:
                load_qwen3()
            except Exception as exc:  # noqa: BLE001
                log("qwen3 download skipped: " + str(exc))
            load_whisper()
            load_model()
            return 0
        if args.wav:
            print(transcribe_wav(args.wav))
            return 0
        serve(args.port)
        return 0
    except OSError as exc:
        if getattr(exc, "winerror", None) == 10048 or "address" in str(exc).lower():
            log("already running")
            return 0
        log("worker failed: " + traceback.format_exc())
        return 1
    except Exception:
        log("worker failed: " + traceback.format_exc())
        return 1


if __name__ == "__main__":
    sys.exit(main())
