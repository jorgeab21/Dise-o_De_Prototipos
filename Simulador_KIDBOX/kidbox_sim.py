import array
import math
import random
import sys
import pygame

# --- CONFIGURACIÓN DE PANTALLA (Nativa ILI9341 320x240 escalada x3) ---
WIDTH, HEIGHT = 320, 240
SCALE = 3
FPS = 60

# --- PALETA DE COLORES RETRO (Compatible con RGB565 de TFT_eSPI) ---
BLACK      = (12, 14, 20)
NAVY       = (18, 32, 68)
DARK_CARD  = (32, 42, 68)
WHITE      = (245, 247, 250)
GRAY       = (130, 140, 160)
YELLOW     = (255, 214, 10)
CYAN       = (0, 212, 255)
GREEN      = (46, 204, 113)
DARK_GREEN = (24, 106, 59)
LIME       = (130, 224, 65)
RED        = (231, 76, 60)
DARK_RED   = (120, 36, 28)
BLUE       = (52, 152, 219)
DARK_BLUE  = (26, 76, 110)
DARK_YEL   = (130, 105, 5)
PURPLE     = (155, 89, 182)
ORANGE     = (243, 156, 18)
BROWN      = (110, 72, 42)
PINK       = (232, 67, 147)

# --- MAPEO ESTRICTO DE LOS 8 BOTONES FÍSICOS DE KIDBOX ---
KEY_MAP = {
    pygame.K_UP:        "UP",
    pygame.K_DOWN:      "DOWN",
    pygame.K_LEFT:      "LEFT",
    pygame.K_RIGHT:     "RIGHT",
    pygame.K_z:         "A",
    pygame.K_RETURN:    "A",
    pygame.K_x:         "B",
    pygame.K_BACKSPACE: "B",
    pygame.K_SPACE:     "START",
    pygame.K_ESCAPE:    "SELECT",
}

# --- TEXTOS BILINGÜES (ES / EN) ---
TEXTS = {
    "ES": {
        "press_start": "PULSA START PARA CONTINUAR",
        "tagline": "CONSOLA COGNITIVA PORTATIL",
        "main_menu": "MENU PRINCIPAL",
        "g1_title": "1. Notas Musicales",
        "g1_sub": "Memoria auditiva y secuencia",
        "g2_title": "2. Memorice",
        "g2_sub": "Memoria visual y atencion",
        "g3_title": "3. Apple Worm",
        "g3_sub": "Logica y planificacion espacial",
        "settings": "4. Ajustes",
        "settings_sub": "Volumen, brillo e idioma",
        "settings_title": "AJUSTES DEL SISTEMA",
        "vol_label": "Volumen:",
        "bri_label": "Brillo:",
        "lang_label": "Idioma:",
        "lang_name": "Espanol",
        "pause_title": "PAUSA",
        "resume": "Continuar",
        "restart_lvl": "Reiniciar Nivel",
        "controls": "Controles",
        "exit_menu": "Salir al Menu",
        "back": "Volver [B]",
        "start_play": "[A] Jugar   [B] Volver",
        "round": "RONDA",
        "record": "RECORD",
        "pairs": "PARES",
        "moves": "MOVS",
        "level": "NIVEL",
        "steps": "PASOS",
        "observe": "Observa la secuencia...",
        "your_turn": "Tu turno",
        "great": "Excelente!",
        "retry_a": "Ups! Pulsa [A] para reintentar",
        "board_done": "TABLERO COMPLETADO!",
        "out_moves": "SIN MOVIMIENTOS!",
        "time_up": "TIEMPO AGOTADO!",
        "out_steps": "SIN ENERGIA!",
        "lvl_clear": "NIVEL COMPLETADO!",
        "all_clear": "JUEGO COMPLETADO!",
        "next_a": "Pulsa [A] para continuar",
        "diff_names": ["FACIL", "MEDIO", "DIFICIL"],
    },
    "EN": {
        "press_start": "PRESS START TO CONTINUE",
        "tagline": "PORTABLE COGNITIVE CONSOLE",
        "main_menu": "MAIN MENU",
        "g1_title": "1. Musical Notes",
        "g1_sub": "Auditory & sequence memory",
        "g2_title": "2. Memory Match",
        "g2_sub": "Visual memory & focus",
        "g3_title": "3. Apple Worm",
        "g3_sub": "Spatial logic & planning",
        "settings": "4. Settings",
        "settings_sub": "Volume, brightness & language",
        "settings_title": "SYSTEM SETTINGS",
        "vol_label": "Volume:",
        "bri_label": "Brightness:",
        "lang_label": "Language:",
        "lang_name": "English",
        "pause_title": "PAUSED",
        "resume": "Resume",
        "restart_lvl": "Restart Level",
        "controls": "Controls",
        "exit_menu": "Exit to Menu",
        "back": "Back [B]",
        "start_play": "[A] Play    [B] Back",
        "round": "ROUND",
        "record": "BEST",
        "pairs": "PAIRS",
        "moves": "MOVES",
        "level": "LEVEL",
        "steps": "STEPS",
        "observe": "Watch the sequence...",
        "your_turn": "Your turn",
        "great": "Awesome!",
        "retry_a": "Oops! Press [A] to retry",
        "board_done": "BOARD CLEARED!",
        "out_moves": "OUT OF MOVES!",
        "time_up": "TIME'S UP!",
        "out_steps": "OUT OF STEPS!",
        "lvl_clear": "LEVEL CLEARED!",
        "all_clear": "ALL LEVELS CLEARED!",
        "next_a": "Press [A] to continue",
        "diff_names": ["EASY", "MEDIUM", "HARD"],
    }
}

# --- NIVELES DE APPLE WORM (Dificultad progresiva en grilla 16x10) ---
WORM_LEVELS = [
    {
        "name_es": "El Escalon",
        "name_en": "The Step",
        "max_steps": None,  # Libre
        "worm": [(4, 6), (3, 6), (2, 6)],
        "apples": [(7, 6)],
        "portal": (12, 5),
        "walls": [(c, 7) for c in range(1, 14)] + [(11, 6), (12, 6), (13, 6)],
    },
    {
        "name_es": "El Puente",
        "name_en": "The Bridge",
        "max_steps": None,  # Libre
        "worm": [(4, 6), (3, 6), (2, 6)],
        "apples": [(5, 6)],
        "portal": (12, 6),
        "walls": [(c, 7) for c in range(1, 6)] + [(c, 7) for c in range(9, 15)],
    },
    {
        "name_es": "Subida Alta",
        "name_en": "High Climb",
        "max_steps": None,  # Libre
        "worm": [(4, 7), (3, 7), (2, 7)],
        "apples": [(6, 7), (8, 7)],
        "portal": (12, 4),
        "walls": [(c, 8) for c in range(1, 14)] + [(c, r) for c in range(10, 14) for r in range(5, 8)],
    },
    {
        "name_es": "El Barranco",
        "name_en": "The Canyon",
        "max_steps": 24,    # Límite de pasos
        "worm": [(3, 4), (2, 4), (1, 4)],
        "apples": [(7, 7), (10, 7)],
        "portal": (13, 4),
        "walls": (
            [(c, r) for c in range(1, 5) for r in range(5, 9)] +
            [(c, 8) for c in range(5, 15)] +
            [(c, r) for c in range(12, 15) for r in range(5, 8)]
        ),
    },
    {
        "name_es": "Islas Flotantes",
        "name_en": "Floating Isles",
        "max_steps": 18,    # Límite estricto
        "worm": [(3, 4), (2, 4), (1, 4)],
        "apples": [(5, 4), (8, 4)],
        "portal": (13, 4),
        "walls": [(c, 5) for c in range(1, 6)] + [(8, 5)] + [(c, 5) for c in range(12, 15)],
    },
    {
        "name_es": "La Escalera",
        "name_en": "The Staircase",
        "max_steps": 22,    # 3 manzanas + escalones
        "worm": [(3, 7), (2, 7), (1, 7)],
        "apples": [(5, 7), (7, 6), (10, 5)],
        "portal": (13, 4),
        "walls": (
            [(c, 8) for c in range(1, 15)] +
            [(c, 7) for c in range(6, 9)] +
            [(c, 6) for c in range(9, 12)] +
            [(c, 5) for c in range(12, 15)]
        ),
    },
]

# --- SINTETIZADOR DE AUDIO CON LÍMITE MÁXIMO AL 80% ---
SAMPLE_RATE = 44100
MAX_16BIT = 32767
SAFE_VOLUME_CAP = 0.80  # Protección auditiva infantil (máx 80% amplitud DAC)


class KidboxAudio:
    def __init__(self):
        self.enabled = False
        self.volume_level = 6  # 0 a 10
        try:
            pygame.mixer.pre_init(SAMPLE_RATE, -16, 2, 512)
            pygame.mixer.init()
            self.enabled = True
        except pygame.error:
            self.enabled = False

    def play_tone(self, freq, duration_ms):
        if not self.enabled or self.volume_level <= 0 or freq <= 0:
            return

        num_samples = int(SAMPLE_RATE * duration_ms / 1000)
        max_safe_amp = int(MAX_16BIT * SAFE_VOLUME_CAP)
        amplitude = int((max_safe_amp / 10) * self.volume_level)

        buf = array.array("h")
        period = SAMPLE_RATE / freq
        fade_samples = min(int(SAMPLE_RATE * 0.005), num_samples // 4)

        for i in range(num_samples):
            val = amplitude if (i % period) < (period / 2) else -amplitude
            if fade_samples > 0:
                if i < fade_samples:
                    val = int(val * (i / fade_samples))
                elif i > num_samples - fade_samples:
                    val = int(val * ((num_samples - i) / fade_samples))
            buf.append(val)
            buf.append(val)

        sound = pygame.mixer.Sound(buffer=buf)
        sound.play()

    def play_sequence_async(self, notes):
        now = pygame.time.get_ticks()
        queue = []
        cursor = now
        for freq, dur, gap in notes:
            queue.append((cursor, freq, dur))
            cursor += dur + gap
        return queue


# --- UTILIDADES GRÁFICAS ---
def draw_text(surface, text, font, color, x, y, center=False):
    img = font.render(text, True, color)
    rect = img.get_rect()
    if center:
        rect.center = (x, y)
    else:
        rect.topleft = (x, y)
    surface.blit(img, rect)
    return rect


def draw_shape_icon(surface, shape_id, cx, cy, size, color):
    """8 figuras geométricas limpias para Memorice (hasta grilla 4x4)."""
    r = size // 2
    if shape_id == 0:  # Círculo
        pygame.draw.circle(surface, color, (cx, cy), r)
        pygame.draw.circle(surface, WHITE, (cx, cy), r, 2)
    elif shape_id == 1:  # Triángulo
        pts = [(cx, cy - r), (cx - r, cy + r), (cx + r, cy + r)]
        pygame.draw.polygon(surface, color, pts)
        pygame.draw.polygon(surface, WHITE, pts, 2)
    elif shape_id == 2:  # Rombo
        pts = [(cx, cy - r), (cx + r, cy), (cx, cy + r), (cx - r, cy)]
        pygame.draw.polygon(surface, color, pts)
        pygame.draw.polygon(surface, WHITE, pts, 2)
    elif shape_id == 3:  # Cruz
        t = max(4, r // 2)
        pygame.draw.rect(surface, color, (cx - t // 2, cy - r, t, r * 2))
        pygame.draw.rect(surface, color, (cx - r, cy - t // 2, r * 2, t))
    elif shape_id == 4:  # Estrella de 5 puntas
        pts = []
        for i in range(10):
            ang = math.radians(-90 + i * 36)
            rad = r if i % 2 == 0 else r * 0.45
            pts.append((cx + int(math.cos(ang) * rad), cy + int(math.sin(ang) * rad)))
        pygame.draw.polygon(surface, color, pts)
    elif shape_id == 5:  # Cuadrado doble
        pygame.draw.rect(surface, color, (cx - r, cy - r, r * 2, r * 2), border_radius=4)
        pygame.draw.rect(surface, WHITE, (cx - r + 3, cy - r + 3, (r - 3) * 2, (r - 3) * 2), 2)
    elif shape_id == 6:  # Hexágono
        pts = []
        for i in range(6):
            ang = math.radians(i * 60)
            pts.append((cx + int(math.cos(ang) * r), cy + int(math.sin(ang) * r)))
        pygame.draw.polygon(surface, color, pts)
        pygame.draw.polygon(surface, WHITE, pts, 2)
    elif shape_id == 7:  # Reloj de arena
        pts1 = [(cx - r, cy - r), (cx + r, cy - r), (cx, cy)]
        pts2 = [(cx, cy), (cx - r, cy + r), (cx + r, cy + r)]
        pygame.draw.polygon(surface, color, pts1)
        pygame.draw.polygon(surface, color, pts2)
        pygame.draw.polygon(surface, WHITE, pts1, 1)
        pygame.draw.polygon(surface, WHITE, pts2, 1)


# --- CLASE PRINCIPAL DE LA CONSOLA KIDBOX ---
class KidboxConsole:
    def __init__(self):
        pygame.init()
        self.audio = KidboxAudio()
        self.window = pygame.display.set_mode((WIDTH * SCALE, HEIGHT * SCALE))
        pygame.display.set_caption("KIDBOX v1.0 - Simulador (320x240)")
        self.screen = pygame.Surface((WIDTH, HEIGHT))
        self.clock = pygame.time.Clock()

        self.f_xl = pygame.font.Font(None, 42)
        self.f_lg = pygame.font.Font(None, 26)
        self.f_md = pygame.font.Font(None, 20)
        self.f_sm = pygame.font.Font(None, 16)

        # Configuración del sistema
        self.brightness = 90  # 20% a 100%
        self.lang = "ES"

        # Máquinas de estado: BOOT -> TITLE -> MENU -> INSTRUCTIONS -> GAME_*
        # Overlays: None, "PAUSE_MENU", "CONTROLS_VIEW", "SETTINGS"
        self.state = "BOOT"
        self.overlay = None
        self.settings_return = None
        self.sound_queue = []

        # Boot
        self.boot_start = pygame.time.get_ticks()
        self.boot_jingle_played = False

        # Navegación de menús
        self.menu_index = 0      # 0..3 (3 juegos + Ajustes)
        self.pause_index = 0     # 0: Continuar, 1: Reiniciar Nivel, 2: Controles, 3: Ajustes, 4: Salir
        self.settings_index = 0  # 0: Volumen, 1: Brillo, 2: Idioma
        self.pending_game = None

        # --- Juego 1: Notas Musicales ---
        self.simon_pads = [
            {"dir": "UP",    "note": "DO",  "freq": 523,  "rect": pygame.Rect(132, 54, 56, 46),  "on": RED,    "off": DARK_RED},
            {"dir": "RIGHT", "note": "MI",  "freq": 659,  "rect": pygame.Rect(196, 109, 56, 46), "on": GREEN,  "off": DARK_GREEN},
            {"dir": "DOWN",  "note": "SOL", "freq": 784,  "rect": pygame.Rect(132, 164, 56, 46), "on": BLUE,   "off": DARK_BLUE},
            {"dir": "LEFT",  "note": "DO+", "freq": 1046, "rect": pygame.Rect(68, 109, 56, 46),  "on": YELLOW, "off": DARK_YEL},
        ]
        self.simon_seq = []
        self.simon_player_idx = 0
        self.simon_phase = "SHOW"
        self.simon_show_idx = 0
        self.simon_timer = 0
        self.simon_active_pad = -1
        self.simon_best = 0
        # 3 Velocidades seleccionables con SELECT: 0 (1X), 1 (1.5X), 2 (2X)
        self.simon_speed_idx = 0

        # --- Juego 2: Memorice ---
        # 3 Dificultades seleccionables con SELECT:
        # 0: Fácil (4x2, libre), 1: Medio (4x3, 15 movs), 2: Difícil (4x4, 20 movs + 50s)
        self.mem_diff_idx = 0
        self.mem_cols = 4
        self.mem_rows = 2
        self.mem_cards = []
        self.mem_cursor = [0, 0]
        self.mem_flipped = []
        self.mem_matched = set()
        self.mem_moves = 0
        self.mem_max_moves = None
        self.mem_time_limit = None
        self.mem_start_ticks = 0
        self.mem_check_timer = 0
        self.mem_win = False
        self.mem_lose_reason = None  # None, "MOVES", "TIME"

        # --- Juego 3: Apple Worm ---
        self.worm_lvl_idx = 0
        self.worm_body = []
        self.worm_apples = []
        self.worm_walls = set()
        self.worm_portal = (0, 0)
        self.worm_steps_left = None
        self.worm_status = "PLAY"  # PLAY, FALLING, LEVEL_CLEAR, ALL_CLEAR, OUT_OF_STEPS
        self.worm_fall_timer = 0

    def t(self, key):
        return TEXTS[self.lang][key]

    # --- INICIALIZADORES ---
    def init_simon(self):
        self.simon_seq = [random.randint(0, 3)]
        self.simon_player_idx = 0
        self.simon_phase = "SHOW"
        self.simon_show_idx = 0
        self.simon_active_pad = -1
        self.simon_timer = pygame.time.get_ticks() + 450
        self.overlay = None

    def init_memorice(self):
        configs = [
            {"cols": 4, "rows": 2, "max_moves": None, "time_limit": None},  # Fácil: 8 cartas libre
            {"cols": 4, "rows": 3, "max_moves": 15,   "time_limit": None},  # Medio: 12 cartas, 15 movs
            {"cols": 4, "rows": 4, "max_moves": 20,   "time_limit": 50},    # Difícil: 16 cartas, 20 movs, 50s
        ]
        cfg = configs[self.mem_diff_idx]
        self.mem_cols = cfg["cols"]
        self.mem_rows = cfg["rows"]
        self.mem_max_moves = cfg["max_moves"]
        self.mem_time_limit = cfg["time_limit"]

        num_pairs = (self.mem_cols * self.mem_rows) // 2
        deck = [i for i in range(num_pairs)] * 2
        random.shuffle(deck)

        self.mem_cards = deck
        self.mem_cursor = [0, 0]
        self.mem_flipped = []
        self.mem_matched = set()
        self.mem_moves = 0
        self.mem_start_ticks = pygame.time.get_ticks()
        self.mem_check_timer = 0
        self.mem_win = False
        self.mem_lose_reason = None
        self.overlay = None

    def init_worm_level(self, idx):
        self.worm_lvl_idx = idx % len(WORM_LEVELS)
        data = WORM_LEVELS[self.worm_lvl_idx]
        self.worm_body = list(data["worm"])
        self.worm_apples = list(data["apples"])
        self.worm_walls = set(data["walls"])
        self.worm_portal = data["portal"]
        self.worm_steps_left = data["max_steps"]
        self.worm_status = "PLAY"
        self.overlay = None

    def restart_current_game(self):
        if self.state == "GAME_SIMON":
            self.init_simon()
        elif self.state == "GAME_MEMORICE":
            self.init_memorice()
        elif self.state == "GAME_WORM":
            self.init_worm_level(self.worm_lvl_idx)

    # --- MANEJO DE INPUT (8 Botones KIDBOX) ---
    def handle_button(self, btn):
        if self.state == "BOOT":
            return

        # 1. Overlays activos (SETTINGS, CONTROLS_VIEW, PAUSE_MENU)
        if self.overlay == "SETTINGS":
            self.handle_settings_input(btn)
            return
        if self.overlay == "CONTROLS_VIEW":
            if btn in ("B", "A", "START"):
                self.overlay = "PAUSE_MENU"
                self.audio.play_tone(500, 45)
            return
        if self.overlay == "PAUSE_MENU":
            self.handle_pause_input(btn)
            return

        # 2. Pantalla de Título ("Pulsa START")
        if self.state == "TITLE":
            if btn == "START":
                self.sound_queue = self.audio.play_sequence_async([(659, 80, 20), (1046, 150, 0)])
                self.state = "MENU"
            return

        # 3. Menú Principal
        if self.state == "MENU":
            self.handle_menu_input(btn)
            return

        # 4. Pantalla de Instrucciones previa al juego
        if self.state == "INSTRUCTIONS":
            self.handle_instructions_input(btn)
            return

        # 5. Dentro de cualquier juego: START abre el Menú de Pausa completo
        if self.state in ("GAME_SIMON", "GAME_MEMORICE", "GAME_WORM"):
            if btn == "START":
                self.pause_index = 0
                self.overlay = "PAUSE_MENU"
                self.audio.play_tone(750, 60)
                return

            if self.state == "GAME_SIMON":
                self.handle_simon_input(btn)
            elif self.state == "GAME_MEMORICE":
                self.handle_memorice_input(btn)
            elif self.state == "GAME_WORM":
                self.handle_worm_input(btn)

    def handle_menu_input(self, btn):
        if btn == "DOWN":
            self.menu_index = (self.menu_index + 1) % 4
            self.audio.play_tone(600, 35)
        elif btn == "UP":
            self.menu_index = (self.menu_index - 1) % 4
            self.audio.play_tone(600, 35)
        elif btn == "A":
            self.audio.play_tone(1046, 70)
            if self.menu_index == 0:
                self.pending_game = "GAME_SIMON"
                self.state = "INSTRUCTIONS"
            elif self.menu_index == 1:
                self.pending_game = "GAME_MEMORICE"
                self.state = "INSTRUCTIONS"
            elif self.menu_index == 2:
                self.pending_game = "GAME_WORM"
                self.state = "INSTRUCTIONS"
            elif self.menu_index == 3:
                self.settings_index = 0
                self.settings_return = None
                self.overlay = "SETTINGS"

    def handle_pause_input(self, btn):
        # 5 opciones: 0 Continuar, 1 Reiniciar Nivel, 2 Controles, 3 Ajustes, 4 Salir al Menu
        if btn in ("START", "B"):
            self.overlay = None
            self.audio.play_tone(900, 50)
        elif btn == "DOWN":
            self.pause_index = (self.pause_index + 1) % 5
            self.audio.play_tone(600, 35)
        elif btn == "UP":
            self.pause_index = (self.pause_index - 1) % 5
            self.audio.play_tone(600, 35)
        elif btn == "A":
            if self.pause_index == 0:    # Continuar
                self.overlay = None
                self.audio.play_tone(900, 50)
            elif self.pause_index == 1:  # Reiniciar Nivel
                self.audio.play_tone(650, 60)
                self.restart_current_game()
            elif self.pause_index == 2:  # Controles del juego actual
                self.overlay = "CONTROLS_VIEW"
                self.audio.play_tone(800, 50)
            elif self.pause_index == 3:  # Ajustes
                self.settings_index = 0
                self.settings_return = "PAUSE_MENU"
                self.overlay = "SETTINGS"
                self.audio.play_tone(800, 50)
            elif self.pause_index == 4:  # Salir al Menú Principal
                self.overlay = None
                self.state = "MENU"
                self.audio.play_tone(380, 90)

    def handle_settings_input(self, btn):
        if btn in ("B", "START"):
            self.overlay = self.settings_return
            self.audio.play_tone(500, 50)
        elif btn == "DOWN":
            self.settings_index = (self.settings_index + 1) % 3
            self.audio.play_tone(600, 35)
        elif btn == "UP":
            self.settings_index = (self.settings_index - 1) % 3
            self.audio.play_tone(600, 35)
        elif btn in ("LEFT", "RIGHT", "A"):
            if self.settings_index == 0:  # Volumen (0..10 con tope 80%)
                if btn == "RIGHT" and self.audio.volume_level < 10:
                    self.audio.volume_level += 1
                    self.audio.play_tone(880, 40)
                elif btn == "LEFT" and self.audio.volume_level > 0:
                    self.audio.volume_level -= 1
                    self.audio.play_tone(440, 40)
            elif self.settings_index == 1:  # Brillo (20%..100%)
                if btn == "RIGHT" and self.brightness < 100:
                    self.brightness += 10
                    self.audio.play_tone(780, 35)
                elif btn == "LEFT" and self.brightness > 20:
                    self.brightness -= 10
                    self.audio.play_tone(520, 35)
            elif self.settings_index == 2:  # Idioma (ES / EN)
                self.lang = "EN" if self.lang == "ES" else "ES"
                self.audio.play_tone(950, 45)

    def handle_instructions_input(self, btn):
        if btn == "A":
            self.audio.play_tone(1200, 80)
            if self.pending_game == "GAME_SIMON":
                self.init_simon()
                self.state = "GAME_SIMON"
            elif self.pending_game == "GAME_MEMORICE":
                self.init_memorice()
                self.state = "GAME_MEMORICE"
            elif self.pending_game == "GAME_WORM":
                self.init_worm_level(0)
                self.state = "GAME_WORM"
        elif btn == "B":
            self.audio.play_tone(400, 60)
            self.state = "MENU"

    def handle_simon_input(self, btn):
        # SELECT cambia la velocidad entre 1X, 1.5X y 2X
        if btn == "SELECT":
            self.simon_speed_idx = (self.simon_speed_idx + 1) % 3
            freqs = [523, 784, 1046]
            self.audio.play_tone(freqs[self.simon_speed_idx], 60)
            return

        if self.simon_phase == "FAIL":
            if btn == "A":
                self.audio.play_tone(880, 70)
                self.init_simon()
            return

        if self.simon_phase != "INPUT":
            return

        dir_to_idx = {"UP": 0, "RIGHT": 1, "DOWN": 2, "LEFT": 3}
        if btn not in dir_to_idx:
            return

        chosen = dir_to_idx[btn]
        pad = self.simon_pads[chosen]
        self.simon_active_pad = chosen
        self.simon_timer = pygame.time.get_ticks() + 180

        expected = self.simon_seq[self.simon_player_idx]
        if chosen == expected:
            self.audio.play_tone(pad["freq"], 150)
            self.simon_player_idx += 1
            if self.simon_player_idx >= len(self.simon_seq):
                score = len(self.simon_seq)
                if score > self.simon_best:
                    self.simon_best = score
                self.simon_phase = "SUCCESS_WAIT"
                self.simon_timer = pygame.time.get_ticks() + 520
        else:
            self.audio.play_tone(180, 380)
            self.simon_phase = "FAIL"

    def handle_memorice_input(self, btn):
        # SELECT alterna dificultad: Fácil (4x2 libre) -> Medio (4x3 movs) -> Difícil (4x4 movs+tiempo)
        if btn == "SELECT":
            self.mem_diff_idx = (self.mem_diff_idx + 1) % 3
            self.audio.play_tone(780, 60)
            self.init_memorice()
            return

        if self.mem_win or self.mem_lose_reason is not None:
            if btn == "A":
                self.audio.play_tone(880, 70)
                self.init_memorice()
            return

        if len(self.mem_flipped) == 2:
            return

        if btn == "UP":
            self.mem_cursor[1] = (self.mem_cursor[1] - 1) % self.mem_rows
            self.audio.play_tone(520, 25)
        elif btn == "DOWN":
            self.mem_cursor[1] = (self.mem_cursor[1] + 1) % self.mem_rows
            self.audio.play_tone(520, 25)
        elif btn == "LEFT":
            self.mem_cursor[0] = (self.mem_cursor[0] - 1) % self.mem_cols
            self.audio.play_tone(520, 25)
        elif btn == "RIGHT":
            self.mem_cursor[0] = (self.mem_cursor[0] + 1) % self.mem_cols
            self.audio.play_tone(520, 25)
        elif btn == "A":
            idx = self.mem_cursor[1] * self.mem_cols + self.mem_cursor[0]
            if idx in self.mem_matched or idx in self.mem_flipped:
                self.audio.play_tone(250, 35)
                return

            self.mem_flipped.append(idx)
            self.audio.play_tone(740, 55)

            if len(self.mem_flipped) == 2:
                self.mem_moves += 1
                c1, c2 = self.mem_flipped
                total_cards = self.mem_cols * self.mem_rows
                if self.mem_cards[c1] == self.mem_cards[c2]:
                    self.mem_matched.add(c1)
                    self.mem_matched.add(c2)
                    self.mem_flipped = []
                    self.audio.play_tone(1175, 130)
                    if len(self.mem_matched) == total_cards:
                        self.mem_win = True
                        self.sound_queue = self.audio.play_sequence_async([
                            (523, 90, 25), (659, 90, 25), (784, 90, 25), (1046, 220, 0)
                        ])
                else:
                    # Verificar si superó el límite de intentos en Medio/Difícil
                    if self.mem_max_moves is not None and self.mem_moves >= self.mem_max_moves:
                        self.mem_lose_reason = "MOVES"
                        self.audio.play_tone(180, 350)
                    else:
                        self.mem_check_timer = pygame.time.get_ticks() + 620

    def handle_worm_input(self, btn):
        # SELECT permite avanzar/seleccionar entre los 6 niveles de dificultad
        if btn == "SELECT":
            self.audio.play_tone(720, 60)
            self.init_worm_level(self.worm_lvl_idx + 1)
            return

        if self.worm_status == "LEVEL_CLEAR":
            if btn == "A":
                self.audio.play_tone(900, 60)
                self.init_worm_level(self.worm_lvl_idx + 1)
            return

        if self.worm_status in ("ALL_CLEAR", "OUT_OF_STEPS"):
            if btn == "A":
                self.audio.play_tone(900, 60)
                target = 0 if self.worm_status == "ALL_CLEAR" else self.worm_lvl_idx
                self.init_worm_level(target)
            return

        if self.worm_status != "PLAY":
            return

        deltas = {"UP": (0, -1), "DOWN": (0, 1), "LEFT": (-1, 0), "RIGHT": (1, 0)}
        if btn not in deltas:
            return

        dx, dy = deltas[btn]
        hx, hy = self.worm_body[0]
        nx, ny = hx + dx, hy + dy

        if not (0 <= nx < 16 and 0 <= ny < 10):
            self.audio.play_tone(200, 35)
            return
        if (nx, ny) in self.worm_walls or (nx, ny) in self.worm_body:
            self.audio.play_tone(200, 35)
            return

        self.worm_body.insert(0, (nx, ny))

        if (nx, ny) in self.worm_apples:
            self.worm_apples.remove((nx, ny))
            self.audio.play_tone(1320, 80)
        else:
            self.worm_body.pop()
            self.audio.play_tone(480, 25)

        if self.worm_steps_left is not None:
            self.worm_steps_left -= 1

        if (nx, ny) == self.worm_portal:
            if self.worm_lvl_idx == len(WORM_LEVELS) - 1:
                self.worm_status = "ALL_CLEAR"
            else:
                self.worm_status = "LEVEL_CLEAR"
            self.sound_queue = self.audio.play_sequence_async([
                (523, 80, 20), (659, 80, 20), (784, 80, 20), (1046, 200, 0)
            ])
            return

        if not self.is_worm_supported():
            self.worm_status = "FALLING"
            self.worm_fall_timer = pygame.time.get_ticks() + 90
        elif self.worm_steps_left is not None and self.worm_steps_left <= 0:
            self.worm_status = "OUT_OF_STEPS"
            self.audio.play_tone(180, 320)

    def is_worm_supported(self):
        solid = self.worm_walls.union(set(self.worm_apples))
        for cx, cy in self.worm_body:
            if (cx, cy + 1) in solid:
                return True
        return False

    # --- ACTUALIZACIÓN TEMPORAL ---
    def update(self):
        now = pygame.time.get_ticks()

        if self.sound_queue:
            start_t, freq, dur = self.sound_queue[0]
            if now >= start_t:
                self.audio.play_tone(freq, dur)
                self.sound_queue.pop(0)

        if self.overlay is not None:
            # Si está pausado en Memorice Difícil, compensar el reloj para no descontar tiempo
            if self.state == "GAME_MEMORICE" and self.mem_time_limit is not None:
                self.mem_start_ticks += int(1000 / FPS)
            return

        if self.state == "BOOT":
            elapsed = now - self.boot_start
            if not self.boot_jingle_played and elapsed > 200:
                self.boot_jingle_played = True
                self.sound_queue = self.audio.play_sequence_async([
                    (523, 100, 25), (659, 100, 25), (784, 100, 25), (1046, 220, 0)
                ])
            if elapsed >= 1900:
                self.state = "TITLE"

        elif self.state == "GAME_SIMON":
            # 3 velocidades: 1X, 1.5X, 2X
            speed_table = [(340, 170), (230, 115), (145, 75)]
            show_dur, gap_dur = speed_table[self.simon_speed_idx]

            if self.simon_phase == "SHOW":
                if self.simon_active_pad != -1 and now >= self.simon_timer:
                    self.simon_active_pad = -1
                    self.simon_timer = now + gap_dur
                elif self.simon_active_pad == -1 and now >= self.simon_timer:
                    if self.simon_show_idx < len(self.simon_seq):
                        pad_id = self.simon_seq[self.simon_show_idx]
                        self.simon_active_pad = pad_id
                        self.audio.play_tone(self.simon_pads[pad_id]["freq"], show_dur - 15)
                        self.simon_show_idx += 1
                        self.simon_timer = now + show_dur
                    else:
                        self.simon_phase = "INPUT"
                        self.simon_player_idx = 0

            elif self.simon_phase == "INPUT":
                if self.simon_active_pad != -1 and now >= self.simon_timer:
                    self.simon_active_pad = -1

            elif self.simon_phase == "SUCCESS_WAIT":
                if now >= self.simon_timer:
                    self.simon_seq.append(random.randint(0, 3))
                    self.simon_phase = "SHOW"
                    self.simon_show_idx = 0
                    self.simon_active_pad = -1
                    self.simon_timer = now + 240

        elif self.state == "GAME_MEMORICE":
            if len(self.mem_flipped) == 2 and now >= self.mem_check_timer:
                self.mem_flipped = []
                self.audio.play_tone(320, 45)

            if (
                not self.mem_win
                and self.mem_lose_reason is None
                and self.mem_time_limit is not None
            ):
                elapsed_sec = (now - self.mem_start_ticks) // 1000
                if elapsed_sec >= self.mem_time_limit:
                    self.mem_lose_reason = "TIME"
                    self.audio.play_tone(180, 350)

        elif self.state == "GAME_WORM":
            if self.worm_status == "FALLING" and now >= self.worm_fall_timer:
                self.worm_body = [(x, y + 1) for (x, y) in self.worm_body]
                if any(y >= 10 for (_, y) in self.worm_body):
                    self.audio.play_tone(160, 260)
                    self.init_worm_level(self.worm_lvl_idx)
                    return
                if self.worm_body[0] == self.worm_portal:
                    self.worm_status = "ALL_CLEAR" if self.worm_lvl_idx == len(WORM_LEVELS) - 1 else "LEVEL_CLEAR"
                    return
                if self.is_worm_supported():
                    if self.worm_steps_left is not None and self.worm_steps_left <= 0:
                        self.worm_status = "OUT_OF_STEPS"
                        self.audio.play_tone(180, 320)
                    else:
                        self.worm_status = "PLAY"
                        self.audio.play_tone(280, 30)
                else:
                    self.worm_fall_timer = now + 90

    # --- CONTENIDO DE CONTROLES POR JUEGO (Usado en Instrucciones y Pausa) ---
    def get_game_controls_info(self, game_id):
        if game_id == "GAME_SIMON":
            title = self.t("g1_title")
            lines = [
                "1. Observa y escucha las luces.",
                "2. Repite la secuencia en orden.",
                "3. Cada ronda suma una nota nueva.",
                "",
                "Cruceta: Elegir color / nota",
                "SELECT (Esc): Velocidad (1X/1.5X/2X)",
                "START (Espacio): Menu de Pausa",
            ] if self.lang == "ES" else [
                "1. Watch and listen to the pads.",
                "2. Repeat the sequence in order.",
                "3. Each round adds a new note.",
                "",
                "D-Pad: Choose color / note",
                "SELECT (Esc): Speed (1X/1.5X/2X)",
                "START (Space): Pause Menu",
            ]
        elif game_id == "GAME_MEMORICE":
            title = self.t("g2_title")
            lines = [
                "1. Encuentra todos los pares iguales.",
                "2. Facil: 4x2 libre | Medio: 4x3 movs",
                "3. Dificil: 4x4 con tiempo y movs.",
                "",
                "Cruceta: Cursor  |  A(Z): Voltear",
                "SELECT (Esc): Cambiar dificultad",
                "START (Espacio): Menu de Pausa",
            ] if self.lang == "ES" else [
                "1. Match all identical pairs.",
                "2. Easy: 4x2 free | Med: 4x3 moves",
                "3. Hard: 4x4 timed + limited moves.",
                "",
                "D-Pad: Cursor  |  A(Z): Flip card",
                "SELECT (Esc): Change difficulty",
                "START (Space): Pause Menu",
            ]
        else:
            title = self.t("g3_title")
            lines = [
                "1. Come manzanas para alargar cuerpo.",
                "2. Cruza barrancos y llega al portal.",
                "3. Niveles 4-6 tienen limite de pasos.",
                "",
                "Cruceta: Mover gusano",
                "SELECT (Esc): Cambiar nivel (1-6)",
                "START (Espacio): Menu de Pausa",
            ] if self.lang == "ES" else [
                "1. Eat apples to grow longer.",
                "2. Bridge gaps to reach the portal.",
                "3. Levels 4-6 have a step limit.",
                "",
                "D-Pad: Move worm",
                "SELECT (Esc): Switch level (1-6)",
                "START (Space): Pause Menu",
            ]
        return title, lines

    # --- RENDERIZADO (320x240) ---
    def draw_boot(self):
        self.screen.fill(NAVY)
        elapsed = pygame.time.get_ticks() - self.boot_start
        progress = min(1.0, elapsed / 1600.0)

        letters = [("K", RED), ("I", YELLOW), ("D", GREEN), ("B", CYAN), ("O", ORANGE), ("X", PURPLE)]
        start_x = 76
        for i, (ch, col) in enumerate(letters):
            offset_y = int(math.sin((elapsed / 130.0) + i * 0.7) * 6) if elapsed < 1300 else 0
            pygame.draw.rect(self.screen, DARK_CARD, (start_x + i * 28 - 4, 74 + offset_y, 24, 34), border_radius=4)
            draw_text(self.screen, ch, self.f_xl, col, start_x + i * 28 + 8, 91 + offset_y, center=True)

        pygame.draw.rect(self.screen, DARK_CARD, (70, 146, 180, 10), border_radius=5)
        pygame.draw.rect(self.screen, CYAN, (72, 148, int(176 * progress), 6), border_radius=4)
        draw_text(self.screen, "v1.0  |  MAX AUDIO CAP 80%", self.f_sm, GRAY, WIDTH // 2, 174, center=True)

    def draw_title(self):
        self.screen.fill(NAVY)
        pygame.draw.rect(self.screen, CYAN, (10, 10, WIDTH - 20, HEIGHT - 20), 2, border_radius=10)

        letters = [("K", RED), ("I", YELLOW), ("D", GREEN), ("B", CYAN), ("O", ORANGE), ("X", PURPLE)]
        start_x = 64
        for i, (ch, col) in enumerate(letters):
            pygame.draw.rect(self.screen, DARK_CARD, (start_x + i * 32 - 3, 52, 28, 40), border_radius=5)
            pygame.draw.rect(self.screen, col, (start_x + i * 32 - 3, 52, 28, 40), 1, border_radius=5)
            draw_text(self.screen, ch, self.f_xl, col, start_x + i * 32 + 11, 72, center=True)

        draw_text(self.screen, self.t("tagline"), self.f_sm, CYAN, WIDTH // 2, 108, center=True)

        if (pygame.time.get_ticks() // 450) % 2 == 0:
            pygame.draw.rect(self.screen, DARK_CARD, (36, 144, WIDTH - 72, 28), border_radius=6)
            pygame.draw.rect(self.screen, YELLOW, (36, 144, WIDTH - 72, 28), 1, border_radius=6)
            draw_text(self.screen, self.t("press_start"), self.f_md, YELLOW, WIDTH // 2, 158, center=True)

        draw_text(self.screen, "START = Espacio / Space", self.f_sm, GRAY, WIDTH // 2, 204, center=True)

    def draw_menu(self):
        self.screen.fill(BLACK)
        pygame.draw.rect(self.screen, NAVY, (0, 0, WIDTH, 32))
        draw_text(self.screen, "KIDBOX", self.f_lg, CYAN, 12, 8)
        draw_text(self.screen, self.t("main_menu"), self.f_sm, WHITE, WIDTH - 108, 10)
        pygame.draw.line(self.screen, CYAN, (0, 32), (WIDTH, 32), 2)

        options = [
            (self.t("g1_title"), self.t("g1_sub"), CYAN),
            (self.t("g2_title"), self.t("g2_sub"), GREEN),
            (self.t("g3_title"), self.t("g3_sub"), LIME),
            (self.t("settings"), self.t("settings_sub"), ORANGE),
        ]

        for i, (title, sub, accent) in enumerate(options):
            y = 40 + i * 44
            selected = (self.menu_index == i)
            bg = DARK_CARD if selected else (20, 24, 34)
            border = YELLOW if selected else (55, 65, 85)
            pygame.draw.rect(self.screen, bg, (16, y, WIDTH - 32, 38), border_radius=6)
            pygame.draw.rect(self.screen, border, (16, y, WIDTH - 32, 38), 2 if selected else 1, border_radius=6)

            prefix = "> " if selected else "  "
            draw_text(self.screen, prefix + title, self.f_md, YELLOW if selected else WHITE, 26, y + 5)
            draw_text(self.screen, sub, self.f_sm, accent if selected else GRAY, 40, y + 21)

        draw_text(self.screen, "Cruceta: Elegir   |   A(Z): Entrar", self.f_sm, GRAY, WIDTH // 2, 226, center=True)

    def draw_instructions_card(self, game_id, footer_text):
        pygame.draw.rect(self.screen, NAVY, (14, 14, WIDTH - 28, HEIGHT - 28), border_radius=8)
        pygame.draw.rect(self.screen, CYAN, (14, 14, WIDTH - 28, HEIGHT - 28), 2, border_radius=8)

        title, lines = self.get_game_controls_info(game_id)
        draw_text(self.screen, title, self.f_md, YELLOW, WIDTH // 2, 34, center=True)
        for idx, line in enumerate(lines):
            col = CYAN if idx >= 4 else WHITE
            draw_text(self.screen, line, self.f_sm, col, 28, 56 + idx * 17)

        draw_text(self.screen, footer_text, self.f_sm, GREEN, WIDTH // 2, 206, center=True)

    def draw_instructions(self):
        self.screen.fill(BLACK)
        self.draw_instructions_card(self.pending_game, self.t("start_play"))

    def draw_simon(self):
        self.screen.fill(BLACK)
        pygame.draw.rect(self.screen, NAVY, (0, 0, WIDTH, 26))
        draw_text(self.screen, f"{self.t('round')}: {len(self.simon_seq)}", self.f_sm, YELLOW, 10, 7)
        spd_labels = ["1X", "1.5X", "2X"]
        draw_text(self.screen, f"VEL:{spd_labels[self.simon_speed_idx]}", self.f_sm, ORANGE, 132, 7)
        draw_text(self.screen, f"{self.t('record')}: {self.simon_best}", self.f_sm, CYAN, 232, 7)

        if self.simon_phase == "SHOW":
            msg, mcol = self.t("observe"), CYAN
        elif self.simon_phase == "INPUT":
            msg, mcol = f"{self.t('your_turn')} ({self.simon_player_idx}/{len(self.simon_seq)})", GREEN
        elif self.simon_phase == "SUCCESS_WAIT":
            msg, mcol = self.t("great"), YELLOW
        else:
            msg, mcol = self.t("retry_a"), RED
        draw_text(self.screen, msg, self.f_sm, mcol, WIDTH // 2, 38, center=True)

        for i, pad in enumerate(self.simon_pads):
            lit = (self.simon_active_pad == i)
            col = pad["on"] if lit else pad["off"]
            pygame.draw.rect(self.screen, col, pad["rect"], border_radius=8)
            pygame.draw.rect(self.screen, WHITE if lit else GRAY, pad["rect"], 2, border_radius=8)
            draw_text(self.screen, pad["dir"], self.f_sm, WHITE, pad["rect"].centerx, pad["rect"].centery - 7, center=True)
            draw_text(self.screen, pad["note"], self.f_sm, WHITE, pad["rect"].centerx, pad["rect"].centery + 8, center=True)

        draw_text(self.screen, "SELECT: Velocidad   |   START: Pausa", self.f_sm, GRAY, WIDTH // 2, 226, center=True)

    def draw_memorice(self):
        self.screen.fill(BLACK)
        pygame.draw.rect(self.screen, NAVY, (0, 0, WIDTH, 26))
        diff_label = self.t("diff_names")[self.mem_diff_idx]
        draw_text(self.screen, diff_label, self.f_sm, CYAN, 10, 7)

        # Mostrar movimientos (actual / máximo si aplica)
        mov_txt = f"{self.t('moves')}:{self.mem_moves}" + (f"/{self.mem_max_moves}" if self.mem_max_moves else "")
        draw_text(self.screen, mov_txt, self.f_sm, YELLOW, 118, 7)

        # Mostrar tiempo restante en Difícil o pares en Fácil/Medio
        if self.mem_time_limit is not None:
            elapsed = (pygame.time.get_ticks() - self.mem_start_ticks) // 1000
            rem = max(0, self.mem_time_limit - elapsed)
            draw_text(self.screen, f"T:{rem}s", self.f_sm, RED if rem <= 10 else GREEN, 262, 7)
        else:
            total_pairs = (self.mem_cols * self.mem_rows) // 2
            draw_text(self.screen, f"{len(self.mem_matched)//2}/{total_pairs}", self.f_sm, GREEN, 275, 7)

        shape_colors = [RED, CYAN, YELLOW, GREEN, PURPLE, ORANGE, PINK, LIME]
        # Ajustar tamaño de carta según filas (2, 3 o 4 filas)
        if self.mem_rows == 2:
            card_w, card_h, gap_x, gap_y = 60, 74, 10, 14
        elif self.mem_rows == 3:
            card_w, card_h, gap_x, gap_y = 58, 52, 10, 8
        else:
            card_w, card_h, gap_x, gap_y = 58, 40, 8, 5

        grid_w = self.mem_cols * card_w + (self.mem_cols - 1) * gap_x
        grid_h = self.mem_rows * card_h + (self.mem_rows - 1) * gap_y
        start_x = (WIDTH - grid_w) // 2
        start_y = 28 + (192 - grid_h) // 2

        for row in range(self.mem_rows):
            for col in range(self.mem_cols):
                idx = row * self.mem_cols + col
                x = start_x + col * (card_w + gap_x)
                y = start_y + row * (card_h + gap_y)
                rect = pygame.Rect(x, y, card_w, card_h)

                revealed = (idx in self.mem_matched) or (idx in self.mem_flipped)
                if revealed:
                    bg = (30, 55, 45) if idx in self.mem_matched else DARK_CARD
                    pygame.draw.rect(self.screen, bg, rect, border_radius=5)
                    pygame.draw.rect(self.screen, GREEN if idx in self.mem_matched else CYAN, rect, 2, border_radius=5)
                    sid = self.mem_cards[idx]
                    icon_sz = 22 if self.mem_rows == 4 else 28
                    draw_shape_icon(self.screen, sid, rect.centerx, rect.centery, icon_sz, shape_colors[sid])
                else:
                    pygame.draw.rect(self.screen, NAVY, rect, border_radius=5)
                    pygame.draw.rect(self.screen, BLUE, rect, 1, border_radius=5)
                    draw_text(self.screen, "?", self.f_md, GRAY, rect.centerx, rect.centery, center=True)

                if [col, row] == self.mem_cursor and not self.mem_win and self.mem_lose_reason is None:
                    pygame.draw.rect(self.screen, YELLOW, rect.inflate(4, 4), 2, border_radius=6)

        if self.mem_win or self.mem_lose_reason is not None:
            pygame.draw.rect(self.screen, (15, 25, 40), (35, 86, 250, 68), border_radius=8)
            border_c = YELLOW if self.mem_win else RED
            pygame.draw.rect(self.screen, border_c, (35, 86, 250, 68), 2, border_radius=8)
            if self.mem_win:
                banner = self.t("board_done")
            elif self.mem_lose_reason == "MOVES":
                banner = self.t("out_moves")
            else:
                banner = self.t("time_up")
            draw_text(self.screen, banner, self.f_md, border_c, WIDTH // 2, 108, center=True)
            draw_text(self.screen, self.t("next_a"), self.f_sm, WHITE, WIDTH // 2, 132, center=True)

        draw_text(self.screen, "SELECT: Dificultad   |   START: Pausa", self.f_sm, GRAY, WIDTH // 2, 226, center=True)

    def draw_worm(self):
        self.screen.fill(BLACK)
        pygame.draw.rect(self.screen, NAVY, (0, 0, WIDTH, 26))
        lvl_data = WORM_LEVELS[self.worm_lvl_idx]
        lvl_name = lvl_data["name_es"] if self.lang == "ES" else lvl_data["name_en"]
        draw_text(self.screen, f"{self.t('level')} {self.worm_lvl_idx + 1}/6: {lvl_name}", self.f_sm, YELLOW, 10, 7)

        if self.worm_steps_left is not None:
            scol = RED if self.worm_steps_left <= 5 else ORANGE
            draw_text(self.screen, f"{self.t('steps')}:{self.worm_steps_left}", self.f_sm, scol, 240, 7)
        else:
            draw_text(self.screen, f"LEN:{len(self.worm_body)}", self.f_sm, LIME, 258, 7)

        cell = 18
        ox, oy = 16, 32

        pygame.draw.rect(self.screen, (18, 22, 32), (ox, oy, 16 * cell, 10 * cell))
        for c in range(17):
            pygame.draw.line(self.screen, (26, 32, 46), (ox + c * cell, oy), (ox + c * cell, oy + 10 * cell))
        for r in range(11):
            pygame.draw.line(self.screen, (26, 32, 46), (ox, oy + r * cell), (ox + 16 * cell, oy + r * cell))

        for wx, wy in self.worm_walls:
            rect = pygame.Rect(ox + wx * cell + 1, oy + wy * cell + 1, cell - 2, cell - 2)
            pygame.draw.rect(self.screen, BROWN, rect, border_radius=3)
            pygame.draw.rect(self.screen, GREEN, (rect.x, rect.y, rect.w, 4), border_radius=2)

        px, py = self.worm_portal
        pcx, pcy = ox + px * cell + cell // 2, oy + py * cell + cell // 2
        pulse = 6 + int(math.sin(pygame.time.get_ticks() / 150.0) * 2)
        pygame.draw.circle(self.screen, CYAN, (pcx, pcy), pulse, 2)
        pygame.draw.circle(self.screen, BLUE, (pcx, pcy), 4)

        for ax, ay in self.worm_apples:
            acx, acy = ox + ax * cell + cell // 2, oy + ay * cell + cell // 2
            pygame.draw.circle(self.screen, RED, (acx, acy + 1), 6)
            pygame.draw.rect(self.screen, GREEN, (acx - 1, acy - 7, 3, 4))

        for i, (sx, sy) in enumerate(self.worm_body):
            srect = pygame.Rect(ox + sx * cell + 2, oy + sy * cell + 2, cell - 4, cell - 4)
            col = LIME if i == 0 else GREEN
            pygame.draw.rect(self.screen, col, srect, border_radius=5)
            if i == 0:
                pygame.draw.circle(self.screen, WHITE, (srect.x + 4, srect.y + 5), 2)
                pygame.draw.circle(self.screen, WHITE, (srect.x + 10, srect.y + 5), 2)
                pygame.draw.circle(self.screen, BLACK, (srect.x + 4, srect.y + 5), 1)
                pygame.draw.circle(self.screen, BLACK, (srect.x + 10, srect.y + 5), 1)

        if self.worm_status in ("LEVEL_CLEAR", "ALL_CLEAR", "OUT_OF_STEPS"):
            pygame.draw.rect(self.screen, (15, 25, 40), (35, 86, 250, 68), border_radius=8)
            bcol = RED if self.worm_status == "OUT_OF_STEPS" else YELLOW
            pygame.draw.rect(self.screen, bcol, (35, 86, 250, 68), 2, border_radius=8)
            if self.worm_status == "ALL_CLEAR":
                banner = self.t("all_clear")
            elif self.worm_status == "LEVEL_CLEAR":
                banner = self.t("lvl_clear")
            else:
                banner = self.t("out_steps")
            draw_text(self.screen, banner, self.f_md, bcol, WIDTH // 2, 108, center=True)
            draw_text(self.screen, self.t("next_a"), self.f_sm, WHITE, WIDTH // 2, 132, center=True)

        draw_text(self.screen, "SELECT: Cambiar Nivel   |   START: Pausa", self.f_sm, GRAY, WIDTH // 2, 226, center=True)

    def draw_pause_overlay(self):
        dim = pygame.Surface((WIDTH, HEIGHT), pygame.SRCALPHA)
        dim.fill((0, 0, 0, 190))
        self.screen.blit(dim, (0, 0))

        box = pygame.Rect(46, 24, 228, 192)
        pygame.draw.rect(self.screen, NAVY, box, border_radius=8)
        pygame.draw.rect(self.screen, YELLOW, box, 2, border_radius=8)
        draw_text(self.screen, self.t("pause_title"), self.f_lg, YELLOW, WIDTH // 2, 44, center=True)

        opts = [
            self.t("resume"),
            self.t("restart_lvl"),
            self.t("controls"),
            self.t("settings")[3:],
            self.t("exit_menu"),
        ]
        for i, label in enumerate(opts):
            y = 66 + i * 28
            sel = (self.pause_index == i)
            if sel:
                pygame.draw.rect(self.screen, DARK_CARD, (60, y - 3, 200, 23), border_radius=5)
                pygame.draw.rect(self.screen, CYAN, (60, y - 3, 200, 23), 1, border_radius=5)
            draw_text(self.screen, ("> " if sel else "  ") + label, self.f_md, YELLOW if sel else WHITE, 70, y)

    def draw_controls_overlay(self):
        dim = pygame.Surface((WIDTH, HEIGHT), pygame.SRCALPHA)
        dim.fill((0, 0, 0, 210))
        self.screen.blit(dim, (0, 0))
        self.draw_instructions_card(self.state, self.t("back"))

    def draw_settings_overlay(self):
        dim = pygame.Surface((WIDTH, HEIGHT), pygame.SRCALPHA)
        dim.fill((0, 0, 0, 200))
        self.screen.blit(dim, (0, 0))

        box = pygame.Rect(24, 24, WIDTH - 48, HEIGHT - 48)
        pygame.draw.rect(self.screen, NAVY, box, border_radius=8)
        pygame.draw.rect(self.screen, CYAN, box, 2, border_radius=8)
        draw_text(self.screen, self.t("settings_title"), self.f_md, YELLOW, WIDTH // 2, 44, center=True)

        # 0: Volumen
        y0 = 66
        s0 = (self.settings_index == 0)
        pygame.draw.rect(self.screen, DARK_CARD if s0 else (20, 28, 52), (36, y0, WIDTH - 72, 36), border_radius=5)
        draw_text(self.screen, ("> " if s0 else "  ") + self.t("vol_label"), self.f_sm, YELLOW if s0 else WHITE, 44, y0 + 5)
        cap_pct = int((self.audio.volume_level / 10) * 80)
        draw_text(self.screen, f"{self.audio.volume_level}/10 (Cap {cap_pct}%)", self.f_sm, GREEN if self.audio.volume_level > 0 else RED, 184, y0 + 5)
        for b in range(10):
            col = GREEN if b < self.audio.volume_level else (45, 55, 75)
            pygame.draw.rect(self.screen, col, (48 + b * 22, y0 + 21, 18, 8), border_radius=2)

        # 1: Brillo
        y1 = 108
        s1 = (self.settings_index == 1)
        pygame.draw.rect(self.screen, DARK_CARD if s1 else (20, 28, 52), (36, y1, WIDTH - 72, 36), border_radius=5)
        draw_text(self.screen, ("> " if s1 else "  ") + self.t("bri_label"), self.f_sm, YELLOW if s1 else WHITE, 44, y1 + 5)
        draw_text(self.screen, f"{self.brightness}%", self.f_sm, CYAN, 240, y1 + 5)
        bars = self.brightness // 10
        for b in range(10):
            col = CYAN if b < bars else (45, 55, 75)
            pygame.draw.rect(self.screen, col, (48 + b * 22, y1 + 21, 18, 8), border_radius=2)

        # 2: Idioma
        y2 = 150
        s2 = (self.settings_index == 2)
        pygame.draw.rect(self.screen, DARK_CARD if s2 else (20, 28, 52), (36, y2, WIDTH - 72, 28), border_radius=5)
        draw_text(self.screen, ("> " if s2 else "  ") + self.t("lang_label"), self.f_sm, YELLOW if s2 else WHITE, 44, y2 + 8)
        draw_text(self.screen, f"< {self.t('lang_name')} >", self.f_sm, ORANGE, 195, y2 + 8)

        draw_text(self.screen, f"<- / ->: Ajustar   {self.t('back')}", self.f_sm, GRAY, WIDTH // 2, 196, center=True)

    # --- LOOP PRINCIPAL ---
    def run(self):
        while True:
            for event in pygame.event.get():
                if event.type == pygame.QUIT:
                    pygame.quit()
                    sys.exit()
                elif event.type == pygame.KEYDOWN:
                    if event.key in KEY_MAP:
                        self.handle_button(KEY_MAP[event.key])

            self.update()

            if self.state == "BOOT":
                self.draw_boot()
            elif self.state == "TITLE":
                self.draw_title()
            elif self.state == "MENU":
                self.draw_menu()
            elif self.state == "INSTRUCTIONS":
                self.draw_instructions()
            elif self.state == "GAME_SIMON":
                self.draw_simon()
            elif self.state == "GAME_MEMORICE":
                self.draw_memorice()
            elif self.state == "GAME_WORM":
                self.draw_worm()

            if self.overlay == "PAUSE_MENU":
                self.draw_pause_overlay()
            elif self.overlay == "CONTROLS_VIEW":
                self.draw_controls_overlay()
            elif self.overlay == "SETTINGS":
                self.draw_settings_overlay()

            # Simulación física del brillo de pantalla (PWM TFT_BL)
            if self.brightness < 100:
                shade = pygame.Surface((WIDTH, HEIGHT), pygame.SRCALPHA)
                alpha = int((100 - self.brightness) * 1.9)
                shade.fill((0, 0, 0, alpha))
                self.screen.blit(shade, (0, 0))

            scaled = pygame.transform.scale(self.screen, (WIDTH * SCALE, HEIGHT * SCALE))
            self.window.blit(scaled, (0, 0))
            pygame.display.flip()
            self.clock.tick(FPS)


if __name__ == "__main__":
    KidboxConsole().run()