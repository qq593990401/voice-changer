import sys
import os

# Add parent directory to path for imports
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from PyQt6.QtWidgets import (
    QApplication, QMainWindow, QWidget, QVBoxLayout, QHBoxLayout,
    QLabel, QSlider, QPushButton, QComboBox, QGroupBox, QGridLayout,
    QFrame, QStatusBar
)
from PyQt6.QtCore import Qt, QTimer, pyqtSignal, QThread
from PyQt6.QtGui import QFont, QPalette, QColor

try:
    from voice_engine import AudioEngine, VoiceProcessor, VoiceProfile
    ENGINE_AVAILABLE = True
except ImportError:
    ENGINE_AVAILABLE = False
    print("Warning: voice_engine module not built. Run build script first.")


class AudioWorker(QThread):
    """Background thread for audio processing"""
    level_updated = pyqtSignal(float, float)  # input_level, output_level

    def __init__(self, engine, processor):
        super().__init__()
        self.engine = engine
        self.processor = processor
        self.running = False

    def run(self):
        self.running = True
        while self.running:
            if self.engine.is_running():
                in_level = self.engine.get_input_level()
                out_level = self.engine.get_output_level()
                self.level_updated.emit(in_level, out_level)
            self.msleep(50)  # 20 FPS for UI updates

    def stop(self):
        self.running = False
        self.wait()


class MainWindow(QMainWindow):
    def __init__(self):
        super().__init__()
        self.engine = None
        self.processor = None
        self.audio_worker = None
        self.voices = self.load_voices()

        self.init_ui()

        if ENGINE_AVAILABLE:
            self.init_audio_engine()

    def load_voices(self):
        """Load available voice profiles"""
        voices = {
            "原声": {"pitch_offset": 0, "formant_shift": 0, "volume": 1.0},
            "机器人": {"pitch_offset": 0, "formant_shift": -2, "volume": 0.9, "enable_echo": True},
            "低沉": {"pitch_offset": -6, "formant_shift": -1, "volume": 1.1},
            "尖锐": {"pitch_offset": 6, "formant_shift": 2, "volume": 0.95},
            "卡通": {"pitch_offset": 4, "formant_shift": 3, "volume": 1.0},
            "外星人": {"pitch_offset": -8, "formant_shift": -4, "volume": 0.85},
        }
        return voices

    def init_ui(self):
        self.setWindowTitle("实时变声器")
        self.setMinimumSize(500, 400)

        # Central widget
        central_widget = QWidget()
        self.setCentralWidget(central_widget)

        # Main layout
        layout = QVBoxLayout(central_widget)
        layout.setSpacing(15)

        # Title
        title = QLabel("🎤 实时变声器")
        title.setFont(QFont("Arial", 18, QFont.Weight.Bold))
        title.setAlignment(Qt.AlignmentFlag.AlignCenter)
        layout.addWidget(title)

        # Voice selection
        voice_group = QGroupBox("音色选择")
        voice_layout = QHBoxLayout()

        self.voice_combo = QComboBox()
        self.voice_combo.addItems(self.voices.keys())
        self.voice_combo.currentTextChanged.connect(self.on_voice_changed)

        voice_layout.addWidget(QLabel("音色:"))
        voice_layout.addWidget(self.voice_combo)
        voice_group.setLayout(voice_layout)
        layout.addWidget(voice_group)

        # Pitch control
        pitch_group = QGroupBox("音调调节")
        pitch_layout = QGridLayout()

        pitch_label = QLabel("0")
        self.pitch_slider = QSlider(Qt.Orientation.Horizontal)
        self.pitch_slider.setMinimum(-12)
        self.pitch_slider.setMaximum(12)
        self.pitch_slider.setValue(0)
        self.pitch_slider.setTickPosition(QSlider.TickPosition.TicksBelow)
        self.pitch_slider.setTickInterval(3)
        self.pitch_slider.valueChanged.connect(lambda v: self.on_pitch_changed(v, pitch_label))

        pitch_layout.addWidget(QLabel("音调:"), 0, 0)
        pitch_layout.addWidget(self.pitch_slider, 0, 1)
        pitch_layout.addWidget(pitch_label, 0, 2)
        pitch_layout.addWidget(QLabel("-12"), 1, 1, alignment=Qt.AlignmentFlag.AlignLeft)
        pitch_layout.addWidget(QLabel("+12"), 1, 1, alignment=Qt.AlignmentFlag.AlignRight)

        pitch_group.setLayout(pitch_layout)
        layout.addWidget(pitch_group)

        # Effects controls
        effects_group = QGroupBox("音效")
        effects_layout = QGridLayout()

        # Volume
        self.volume_slider = QSlider(Qt.Orientation.Horizontal)
        self.volume_slider.setMinimum(0)
        self.volume_slider.setMaximum(200)
        self.volume_slider.setValue(100)
        self.volume_slider.valueChanged.connect(self.on_volume_changed)

        effects_layout.addWidget(QLabel("音量:"), 0, 0)
        effects_layout.addWidget(self.volume_slider, 0, 1)

        # Reverb
        self.reverb_check = QPushButton("混响")
        self.reverb_check.setCheckable(True)
        self.reverb_check.clicked.connect(self.on_reverb_changed)

        self.reverb_slider = QSlider(Qt.Orientation.Horizontal)
        self.reverb_slider.setMinimum(0)
        self.reverb_slider.setMaximum(100)
        self.reverb_slider.setValue(50)
        self.reverb_slider.setEnabled(False)
        self.reverb_slider.valueChanged.connect(self.on_reverb_strength_changed)

        effects_layout.addWidget(self.reverb_check, 1, 0)
        effects_layout.addWidget(self.reverb_slider, 1, 1)

        # Echo
        self.echo_check = QPushButton("回声")
        self.echo_check.setCheckable(True)
        self.echo_check.clicked.connect(self.on_echo_changed)

        self.echo_slider = QSlider(Qt.Orientation.Horizontal)
        self.echo_slider.setMinimum(0)
        self.echo_slider.setMaximum(100)
        self.echo_slider.setValue(50)
        self.echo_slider.setEnabled(False)
        self.echo_slider.valueChanged.connect(self.on_echo_strength_changed)

        effects_layout.addWidget(self.echo_check, 2, 0)
        effects_layout.addWidget(self.echo_slider, 2, 1)

        effects_group.setLayout(effects_layout)
        layout.addWidget(effects_group)

        # Audio levels visualization
        levels_group = QGroupBox("音频监控")
        levels_layout = QGridLayout()

        self.input_level = QFrame()
        self.input_level.setFrameStyle(QFrame.Shape.Box)
        self.input_level.setMinimumHeight(20)
        self.input_level.setStyleSheet("QFrame { background-color: #333; }")

        self.output_level = QFrame()
        self.output_level.setFrameStyle(QFrame.Shape.Box)
        self.output_level.setMinimumHeight(20)
        self.output_level.setStyleSheet("QFrame { background-color: #333; }")

        levels_layout.addWidget(QLabel("输入:"), 0, 0)
        levels_layout.addWidget(self.input_level, 0, 1)
        levels_layout.addWidget(QLabel("输出:"), 1, 0)
        levels_layout.addWidget(self.output_level, 1, 1)

        levels_group.setLayout(levels_layout)
        layout.addWidget(levels_group)

        # Control buttons
        button_layout = QHBoxLayout()

        self.start_button = QPushButton("开始")
        self.start_button.setMinimumHeight(40)
        self.start_button.setStyleSheet("""
            QPushButton { background-color: #4CAF50; color: white; font-size: 14px; border-radius: 5px; }
            QPushButton:hover { background-color: #45a049; }
        """)
        self.start_button.clicked.connect(self.on_start_clicked)

        self.stop_button = QPushButton("停止")
        self.stop_button.setMinimumHeight(40)
        self.stop_button.setEnabled(False)
        self.stop_button.setStyleSheet("""
            QPushButton { background-color: #f44336; color: white; font-size: 14px; border-radius: 5px; }
            QPushButton:hover { background-color: #da190b; }
        """)

        button_layout.addWidget(self.start_button)
        button_layout.addWidget(self.stop_button)
        layout.addLayout(button_layout)

        # Status bar
        self.status_bar = QStatusBar()
        self.setStatusBar(self.status_bar)
        self.status_bar.showMessage("就绪" if ENGINE_AVAILABLE else "引擎未加载")

    def init_audio_engine(self):
        """Initialize the audio engine"""
        try:
            self.engine = AudioEngine()
            self.engine.initialize(48000, 256)

            self.processor = VoiceProcessor()

            # Set up audio callback
            self.engine.set_callback(self.audio_callback)

            # Start level monitoring thread
            self.audio_worker = AudioWorker(self.engine, self.processor)
            self.audio_worker.level_updated.connect(self.update_levels)
            self.audio_worker.start()

            self.status_bar.showMessage("引擎已初始化")

        except Exception as e:
            self.status_bar.showMessage(f"引擎初始化失败: {e}")

    def audio_callback(self, input_data, output_data, frame_count):
        """Process audio through voice processor"""
        if self.processor:
            # Create temporary buffer for processing
            temp = [0.0] * frame_count
            self.processor.process(input_data, temp, frame_count)
            for i in range(frame_count):
                output_data[i] = temp[i]
        else:
            # Pass through
            for i in range(frame_count):
                output_data[i] = input_data[i]

    def update_levels(self, input_level, output_level):
        """Update audio level visualization"""
        # Update input level (green to red gradient)
        in_color = self.get_level_color(input_level)
        self.input_level.setStyleSheet(f"QFrame {{ background-color: {in_color}; }}")

        # Update output level
        out_color = self.get_level_color(output_level)
        self.output_level.setStyleSheet(f"QFrame {{ background-color: {out_color}; }}")

    def get_level_color(self, level):
        """Get color based on audio level"""
        if level < 0.3:
            return "#4CAF50"  # Green
        elif level < 0.6:
            return "#FFC107"  # Yellow
        else:
            return "#f44336"  # Red

    def on_voice_changed(self, voice_name):
        """Handle voice selection"""
        if voice_name not in self.voices:
            return

        voice = self.voices[voice_name]
        if self.processor:
            self.processor.set_pitch(voice.get("pitch_offset", 0))
            self.pitch_slider.setValue(voice.get("pitch_offset", 0))
            self.processor.set_volume(voice.get("volume", 1.0))
            self.volume_slider.setValue(int(voice.get("volume", 1.0) * 100))

        self.status_bar.showMessage(f"已切换到: {voice_name}")

    def on_pitch_changed(self, value, label):
        """Handle pitch slider change"""
        label.setText(str(value))
        if self.processor:
            self.processor.set_pitch(float(value))

    def on_volume_changed(self, value):
        """Handle volume slider change"""
        if self.processor:
            self.processor.set_volume(value / 100.0)

    def on_reverb_changed(self, checked):
        """Handle reverb toggle"""
        self.reverb_slider.setEnabled(checked)
        if self.processor:
            self.processor.set_reverb(checked, self.reverb_slider.value() / 100.0)

    def on_reverb_strength_changed(self, value):
        """Handle reverb strength change"""
        if self.processor and self.reverb_check.isChecked():
            self.processor.set_reverb(True, value / 100.0)

    def on_echo_changed(self, checked):
        """Handle echo toggle"""
        self.echo_slider.setEnabled(checked)
        if self.processor:
            self.processor.set_echo(checked, self.echo_slider.value() / 100.0, 0.5)

    def on_echo_strength_changed(self, value):
        """Handle echo strength change"""
        if self.processor and self.echo_check.isChecked():
            self.processor.set_echo(True, value / 100.0, 0.5)

    def on_start_clicked(self):
        """Start audio processing"""
        if self.engine:
            self.engine.start()
            self.start_button.setEnabled(False)
            self.stop_button.setEnabled(True)
            self.status_bar.showMessage("正在处理音频...")

    def on_stop_clicked(self):
        """Stop audio processing"""
        if self.engine:
            self.engine.stop()
            self.start_button.setEnabled(True)
            self.stop_button.setEnabled(False)
            self.status_bar.showMessage("已停止")

    def closeEvent(self, event):
        """Clean up on close"""
        if self.audio_worker:
            self.audio_worker.stop()
        if self.engine:
            self.engine.stop()
        event.accept()


def main():
    app = QApplication(sys.argv)
    app.setStyle("Fusion")

    # Dark theme
    palette = QPalette()
    palette.setColor(QPalette.ColorRole.Window, QColor(53, 53, 53))
    palette.setColor(QPalette.ColorRole.WindowText, Qt.GlobalColor.white)
    palette.setColor(QPalette.ColorRole.Base, QColor(25, 25, 25))
    palette.setColor(QPalette.ColorRole.AlternateBase, QColor(53, 53, 53))
    palette.setColor(QPalette.ColorRole.ToolTipBase, Qt.GlobalColor.white)
    palette.setColor(QPalette.ColorRole.ToolTipText, Qt.GlobalColor.white)
    palette.setColor(QPalette.ColorRole.Text, Qt.GlobalColor.white)
    palette.setColor(QPalette.ColorRole.Button, QColor(53, 53, 53))
    palette.setColor(QPalette.ColorRole.ButtonText, Qt.GlobalColor.white)
    palette.setColor(QPalette.ColorRole.BrightText, Qt.GlobalColor.red)
    palette.setColor(QPalette.ColorRole.Link, QColor(42, 130, 218))
    palette.setColor(QPalette.ColorRole.Highlight, QColor(42, 130, 218))
    palette.setColor(QPalette.ColorRole.HighlightedText, Qt.GlobalColor.black)
    app.setPalette(palette)

    window = MainWindow()
    window.show()
    sys.exit(app.exec())


if __name__ == "__main__":
    main()
