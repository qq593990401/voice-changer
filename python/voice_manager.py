"""
音色包管理器
"""
import os
import json
from typing import Dict, Optional


class VoiceManager:
    """管理音色包加载和切换"""

    def __init__(self, voices_dir: str = "voices"):
        self.voices_dir = voices_dir
        self.voices: Dict[str, dict] = {}
        self.current_voice = None

        # Default built-in voices
        self._init_default_voices()

    def _init_default_voices(self):
        """Initialize default voice profiles"""
        self.voices = {
            "原声": {
                "name": "原声",
                "pitch_offset": 0.0,
                "formant_shift": 0.0,
                "volume": 1.0,
                "enable_reverb": False,
                "enable_echo": False,
            },
            "机器人": {
                "name": "机器人",
                "pitch_offset": 0.0,
                "formant_shift": -2.0,
                "volume": 0.9,
                "enable_reverb": False,
                "enable_echo": True,
                "echo_delay": 0.3,
                "echo_feedback": 0.5,
            },
            "低沉": {
                "name": "低沉",
                "pitch_offset": -6.0,
                "formant_shift": -1.0,
                "volume": 1.1,
                "enable_reverb": True,
                "enable_echo": False,
            },
            "尖锐": {
                "name": "尖锐",
                "pitch_offset": 6.0,
                "formant_shift": 2.0,
                "volume": 0.95,
                "enable_reverb": False,
                "enable_echo": False,
            },
            "卡通": {
                "name": "卡通",
                "pitch_offset": 4.0,
                "formant_shift": 3.0,
                "volume": 1.0,
                "enable_reverb": True,
                "enable_echo": False,
            },
            "外星人": {
                "name": "外星人",
                "pitch_offset": -8.0,
                "formant_shift": -4.0,
                "volume": 0.85,
                "enable_reverb": True,
                "enable_echo": True,
                "echo_delay": 0.5,
            },
        }

    def load_voices_from_dir(self) -> int:
        """Load voice profiles from voices directory"""
        if not os.path.exists(self.voices_dir):
            return 0

        loaded = 0
        for filename in os.listdir(self.voices_dir):
            if filename.endswith('.json'):
                filepath = os.path.join(self.voices_dir, filename)
                try:
                    with open(filepath, 'r', encoding='utf-8') as f:
                        voice_data = json.load(f)
                        name = voice_data.get('name', filename[:-5])
                        self.voices[name] = voice_data
                        loaded += 1
                except Exception as e:
                    print(f"Failed to load voice {filename}: {e}")

        return loaded

    def get_voice(self, name: str) -> Optional[dict]:
        """Get voice profile by name"""
        return self.voices.get(name)

    def get_voice_names(self) -> list:
        """Get list of all voice names"""
        return list(self.voices.keys())

    def add_voice(self, name: str, voice_data: dict):
        """Add or update a voice profile"""
        voice_data['name'] = name
        self.voices[name] = voice_data

    def save_voice(self, name: str, filepath: Optional[str] = None) -> bool:
        """Save voice profile to file"""
        if name not in self.voices:
            return False

        if filepath is None:
            filepath = os.path.join(self.voices_dir, f"{name}.json")

        try:
            os.makedirs(self.voices_dir, exist_ok=True)
            with open(filepath, 'w', encoding='utf-8') as f:
                json.dump(self.voices[name], f, indent=2, ensure_ascii=False)
            return True
        except Exception as e:
            print(f"Failed to save voice {name}: {e}")
            return False

    def delete_voice(self, name: str) -> bool:
        """Delete a voice profile"""
        if name in self.voices:
            del self.voices[name]
            return True
        return False


# Example usage
if __name__ == "__main__":
    manager = VoiceManager()
    print("Available voices:", manager.get_voice_names())
