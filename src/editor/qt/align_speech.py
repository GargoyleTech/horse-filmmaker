"""Offline English phoneme timing for the native editor. No WAV is modified."""
from pathlib import Path
import re
import sys

def analyze(audio, hint):
    speech = Path(__file__).resolve().parents[3] / 'build/native/speech'
    sys.path.insert(0, str(speech))
    from pocketsphinx import Decoder, get_model_path
    decoder = Decoder(lm=None, loglevel="ERROR", samprate=16000)
    def decode():
        decoder.start_utt()
        decoder.process_raw(audio, full_utt=True)
        decoder.end_utt()

    if hint:
        words = re.findall("[a-z]+(?:'[a-z]+)*", hint.lower().replace("\u2019", "'"))
        if not words:
            raise ValueError("Write the spoken words in English. Spell out numbers.")
        missing = [word for word in dict.fromkeys(words) if not decoder.lookup_word(word)]
        if missing:
            raise ValueError("Unknown words in the transcript. Check spelling or leave it blank. " + ", ".join(missing[:8]))
        decoder.set_align_text(" ".join(words))
        decode()
        decoder.set_alignment()
        decode()
        for p in decoder.get_alignment().phones():
            yield p.name, p.start, p.start + p.duration
    else:
        lm = Path(get_model_path()) / "en-us/en-us-phone.lm.bin"
        decoder.add_allphone_file("phones", str(lm))
        decoder.activate_search("phones")
        decode()
        for p in decoder.seg() or ():
            yield p.word, p.start_frame, p.end_frame + 1

if __name__ == "__main__":
    try:
        with open(sys.argv[1], "rb") as stream:
            text = stream.readline().decode("utf-8").strip()
            pcm = stream.read()
        for phone, start, end in analyze(pcm, text):
            if phone not in {"SIL", "SPN", "+NSN+", "+SPN+"} and end > start:
                print(phone.lower(), start * 100, end * 100)
    except ImportError:
        sys.exit("Offline English analysis requires the x64 PocketSphinx package. Run install_speech.py with the Python used by the launcher.")
    except Exception as error:
        sys.exit("Speech analysis failed. " + str(error))
