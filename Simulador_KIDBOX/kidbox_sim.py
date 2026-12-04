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
RED        = (231, 76, 60)
DARK_RED   = (120, 36, 28)
BLUE       = (52, 152, 219)
DARK_BLUE  = (26, 76, 110)
DARK_YEL   = (130, 105, 5)
PURPLE     = (155, 89, 182)
ORANGE     = (243, 156, 18)

# --- MAPEO ESTRICTO DE LOS 8 BOTONES FÍSICOS DE KIDBOX ---
# Cruceta: Flechas | A: Z o Enter | B: X o Backspace | START: Espacio | SELECT: Esc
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

# --- SINTETIZADOR DE AUDIO CON LÍMITE MÁXIMO AL 80% ---
SAMPLE_RATE = 44100
MAX_16BIT = 32767
SAFE_VOLUME_CAP = 0.80  # Límite estricto del 80% para protección auditiva


class KidboxAudio:
    def __init__(self):
        self.enabled = False
        self.volume_level = 6  # Escala de 0 a 10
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
        # Amplitud limitada al 80% del máximo DAC de 16 bits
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
            buf.append(val)  # Canal Izquierdo
            buf.append(val)  # Canal Derecho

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


# --- UTILIDADES DE DIBUJO ---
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
    """6 figuras geométricas limpias para el Memorice (100% portables a TFT_eSPI en C++)."""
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
        pygame.draw.rect(surface, WHITE, (cx - r + 4, cy - r + 4, (r - 4) * 2, (r - 4) * 2), 2)


# --- CLASE PRINCIPAL DE LA CONSOLA KIDBOX ---
class KidboxConsole:
    def __init__(self):
        pygame.init()
        self.audio = KidboxAudio()
        self.window = pygame.display.set_mode((WIDTH * SCALE, HEIGHT * SCALE))
        pygame.display.set_caption("KIDBOX v1.0 - Simulador de Consola (320x240)")
        self.screen = pygame.Surface((WIDTH, HEIGHT))
        self.clock = pygame.time.Clock()

        self.f_xl = pygame.font.Font(None, 42)
        self.f_lg = pygame.font.Font(None, 26)
        self.f_md = pygame.font.Font(None, 20)
        self.f_sm = pygame.font.Font(None, 16)

        self.state = "BOOT"
        self.paused = False
        self.sound_queue = []

        # Animación de encendido
        self.boot_start = pygame.time.get_ticks()
        self.boot_jingle_played = False

        # Menú principal (0: Notas Musicales, 1: Memorice, 2: Volumen)
        self.menu_index = 0
        self.pending_game = None

        # --- Juego 1: Notas Musicales (Simon) ---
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

        # --- Juego 2: Memorice Espacial ---
        self.mem_cards = []
        self.mem_cursor = [0, 0]
        self.mem_flipped = []
        self.mem_matched = set()
        self.mem_moves = 0
        self.mem_check_timer = 0
        self.mem_win = False

    def init_simon(self):
        self.simon_seq = [random.randint(0, 3)]
        self.simon_player_idx = 0
        self.simon_phase = "SHOW"
        self.simon_show_idx = 0
        self.simon_active_pad = -1
        self.simon_timer = pygame.time.get_ticks() + 500
        self.paused = False

    def init_memorice(self):
        deck = [i for i in range(6)] * 2
        random.shuffle(deck)
        self.mem_cards = deck
        self.mem_cursor = [0, 0]
        self.mem_flipped = []
        self.mem_matched = set()
        self.mem_moves = 0
        self.mem_check_timer = 0
        self.mem_win = False
        self.paused = False

    # --- MANEJO DE INPUT (Solo 8 botones KIDBOX) ---
    def handle_button(self, btn):
        if btn == "SELECT" and self.state != "BOOT":
            self.audio.play_tone(350, 90)
            self.state = "MENU"
            self.paused = False
            return

        if btn == "START" and self.state in ("GAME_SIMON", "GAME_MEMORICE"):
            self.paused = not self.paused
            self.audio.play_tone(700 if self.paused else 900, 60)
            return

        if self.paused:
            return

        if self.state == "MENU":
            self.handle_menu_input(btn)
        elif self.state == "INSTRUCTIONS":
            self.handle_instructions_input(btn)
        elif self.state == "GAME_SIMON":
            self.handle_simon_input(btn)
        elif self.state == "GAME_MEMORICE":
            self.handle_memorice_input(btn)

    def handle_menu_input(self, btn):
        if btn == "DOWN":
            self.menu_index = (self.menu_index + 1) % 3
            self.audio.play_tone(600, 40)
        elif btn == "UP":
            self.menu_index = (self.menu_index - 1) % 3
            self.audio.play_tone(600, 40)
        elif self.menu_index == 2 and btn in ("LEFT", "RIGHT"):
            if btn == "RIGHT" and self.audio.volume_level < 10:
                self.audio.volume_level += 1
                self.audio.play_tone(880, 45)
            elif btn == "LEFT" and self.audio.volume_level > 0:
                self.audio.volume_level -= 1
                self.audio.play_tone(440, 45)
        elif btn == "A":
            if self.menu_index == 0:
                self.audio.play_tone(1046, 80)
                self.pending_game = "GAME_SIMON"
                self.state = "INSTRUCTIONS"
            elif self.menu_index == 1:
                self.audio.play_tone(1046, 80)
                self.pending_game = "GAME_MEMORICE"
                self.state = "INSTRUCTIONS"

    def handle_instructions_input(self, btn):
        if btn == "A":
            self.audio.play_tone(1200, 90)
            if self.pending_game == "GAME_SIMON":
                self.init_simon()
                self.state = "GAME_SIMON"
            elif self.pending_game == "GAME_MEMORICE":
                self.init_memorice()
                self.state = "GAME_MEMORICE"
        elif btn == "B":
            self.audio.play_tone(400, 70)
            self.state = "MENU"

    def handle_simon_input(self, btn):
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
        self.simon_timer = pygame.time.get_ticks() + 220

        expected = self.simon_seq[self.simon_player_idx]
        if chosen == expected:
            self.audio.play_tone(pad["freq"], 180)
            self.simon_player_idx += 1
            if self.simon_player_idx >= len(self.simon_seq):
                score = len(self.simon_seq)
                if score > self.simon_best:
                    self.simon_best = score
                self.simon_phase = "SUCCESS_WAIT"
                self.simon_timer = pygame.time.get_ticks() + 650
        else:
            self.audio.play_tone(180, 400)
            self.simon_phase = "FAIL"

    def handle_memorice_input(self, btn):
        if self.mem_win:
            if btn == "A":
                self.audio.play_tone(880, 70)
                self.init_memorice()
            return

        if len(self.mem_flipped) == 2:
            return

        if btn == "UP":
            self.mem_cursor[1] = (self.mem_cursor[1] - 1) % 3
            self.audio.play_tone(520, 25)
        elif btn == "DOWN":
            self.mem_cursor[1] = (self.mem_cursor[1] + 1) % 3
            self.audio.play_tone(520, 25)
        elif btn == "LEFT":
            self.mem_cursor[0] = (self.mem_cursor[0] - 1) % 4
            self.audio.play_tone(520, 25)
        elif btn == "RIGHT":
            self.mem_cursor[0] = (self.mem_cursor[0] + 1) % 4
            self.audio.play_tone(520, 25)
        elif btn == "A":
            idx = self.mem_cursor[1] * 4 + self.mem_cursor[0]
            if idx in self.mem_matched or idx in self.mem_flipped:
                self.audio.play_tone(250, 40)
                return

            self.mem_flipped.append(idx)
            self.audio.play_tone(740, 60)

            if len(self.mem_flipped) == 2:
                self.mem_moves += 1
                c1, c2 = self.mem_flipped
                if self.mem_cards[c1] == self.mem_cards[c2]:
                    self.mem_matched.add(c1)
                    self.mem_matched.add(c2)
                    self.mem_flipped = []
                    self.audio.play_tone(1175, 140)
                    if len(self.mem_matched) == 12:
                        self.mem_win = True
                        self.sound_queue = self.audio.play_sequence_async([
                            (523, 100, 30), (659, 100, 30), (784, 100, 30), (1046, 250, 0)
                        ])
                else:
                    self.mem_check_timer = pygame.time.get_ticks() + 700

    # --- ACTUALIZACIÓN TEMPORAL ---
    def update(self):
        now = pygame.time.get_ticks()

        if self.sound_queue:
            start_t, freq, dur = self.sound_queue[0]
            if now >= start_t:
                self.audio.play_tone(freq, dur)
                self.sound_queue.pop(0)

        if self.paused:
            return

        if self.state == "BOOT":
            elapsed = now - self.boot_start
            if not self.boot_jingle_played and elapsed > 250:
                self.boot_jingle_played = True
                self.sound_queue = self.audio.play_sequence_async([
                    (523, 110, 30), (659, 110, 30), (784, 110, 30), (1046, 240, 0)
                ])
            if elapsed >= 2200:
                self.state = "MENU"

        elif self.state == "GAME_SIMON":
            if self.simon_phase == "SHOW":
                if self.simon_active_pad != -1 and now >= self.simon_timer:
                    self.simon_active_pad = -1
                    self.simon_timer = now + 180
                elif self.simon_active_pad == -1 and now >= self.simon_timer:
                    if self.simon_show_idx < len(self.simon_seq):
                        pad_id = self.simon_seq[self.simon_show_idx]
                        self.simon_active_pad = pad_id
                        self.audio.play_tone(self.simon_pads[pad_id]["freq"], 320)
                        self.simon_show_idx += 1
                        self.simon_timer = now + 380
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
                    self.simon_timer = now + 300

        elif self.state == "GAME_MEMORICE":
            if len(self.mem_flipped) == 2 and now >= self.mem_check_timer:
                self.mem_flipped = []
                self.audio.play_tone(320, 50)

    # --- RENDERIZADO (320x240) ---
    def draw_boot(self):
        self.screen.fill(NAVY)
        elapsed = pygame.time.get_ticks() - self.boot_start
        progress = min(1.0, elapsed / 1800.0)

        letters = [("K", RED), ("I", YELLOW), ("D", GREEN), ("B", CYAN), ("O", ORANGE), ("X", PURPLE)]
        start_x = 76
        for i, (ch, col) in enumerate(letters):
            offset_y = int(math.sin((elapsed / 140.0) + i * 0.7) * 6) if elapsed < 1400 else 0
            pygame.draw.rect(self.screen, DARK_CARD, (start_x + i * 28 - 4, 72 + offset_y, 24, 34), border_radius=4)
            draw_text(self.screen, ch, self.f_xl, col, start_x + i * 28 + 8, 89 + offset_y, center=True)

        draw_text(self.screen, "v1.0  |  CONSOLA COGNITIVA", self.f_sm, WHITE, WIDTH // 2, 126, center=True)

        pygame.draw.rect(self.screen, DARK_CARD, (70, 152, 180, 12), border_radius=6)
        pygame.draw.rect(self.screen, CYAN, (72, 154, int(176 * progress), 8), border_radius=4)
        draw_text(self.screen, "Audio seguro: Max 80%", self.f_sm, GRAY, WIDTH // 2, 182, center=True)

    def draw_menu(self):
        self.screen.fill(BLACK)
        pygame.draw.rect(self.screen, NAVY, (0, 0, WIDTH, 36))
        draw_text(self.screen, "KIDBOX", self.f_lg, CYAN, 14, 10)
        draw_text(self.screen, "MENU PRINCIPAL", self.f_sm, WHITE, WIDTH - 104, 12)
        pygame.draw.line(self.screen, CYAN, (0, 36), (WIDTH, 36), 2)

        items = [
            ("1. Notas Musicales", "Memoria auditiva y secuencia"),
            ("2. Memorice",        "Memoria visual y atencion"),
        ]

        for i, (title, sub) in enumerate(items):
            y = 52 + i * 50
            selected = (self.menu_index == i)
            bg = DARK_CARD if selected else (20, 24, 34)
            border = YELLOW if selected else GRAY
            pygame.draw.rect(self.screen, bg, (20, y, 280, 42), border_radius=6)
            pygame.draw.rect(self.screen, border, (20, y, 280, 42), 2 if selected else 1, border_radius=6)

            prefix = "> " if selected else "  "
            draw_text(self.screen, prefix + title, self.f_md, YELLOW if selected else WHITE, 30, y + 6)
            draw_text(self.screen, sub, self.f_sm, CYAN if selected else GRAY, 44, y + 24)

        # Controlador de Volumen (Opción 2)
        vy = 156
        v_sel = (self.menu_index == 2)
        pygame.draw.rect(self.screen, DARK_CARD if v_sel else (20, 24, 34), (20, vy, 280, 46), border_radius=6)
        pygame.draw.rect(self.screen, YELLOW if v_sel else GRAY, (20, vy, 280, 46), 2 if v_sel else 1, border_radius=6)

        label = "> Volumen:" if v_sel else "  Volumen:"
        draw_text(self.screen, label, self.f_md, YELLOW if v_sel else WHITE, 30, vy + 7)
        pct_real = int((self.audio.volume_level / 10) * 80)
        draw_text(self.screen, f"{self.audio.volume_level}/10 (Cap {pct_real}%)", self.f_sm, GREEN if self.audio.volume_level > 0 else RED, 195, vy + 9)

        for b in range(10):
            bx = 34 + b * 25
            col = GREEN if b < self.audio.volume_level else (45, 50, 65)
            pygame.draw.rect(self.screen, col, (bx, vy + 27, 20, 10), border_radius=2)

        draw_text(self.screen, "Cruceta: Navegar/Vol   A(Z): Entrar", self.f_sm, GRAY, WIDTH // 2, 224, center=True)

    def draw_instructions(self):
        self.screen.fill(BLACK)
        pygame.draw.rect(self.screen, NAVY, (16, 16, WIDTH - 32, HEIGHT - 32), border_radius=8)
        pygame.draw.rect(self.screen, CYAN, (16, 16, WIDTH - 32, HEIGHT - 32), 2, border_radius=8)

        if self.pending_game == "GAME_SIMON":
            draw_text(self.screen, "COMO JUGAR: NOTAS MUSICALES", self.f_md, YELLOW, WIDTH // 2, 36, center=True)
            lines = [
                "1. Observa y escucha las luces.",
                "2. Repite la secuencia en orden.",
                "3. Cada ronda agrega una nota!",
                "",
                "CONTROLES:",
                "Cruceta (Flechas): Elegir color",
                "START (Espacio): Pausar juego",
                "SELECT (Esc): Volver al menu",
            ]
        else:
            draw_text(self.screen, "COMO JUGAR: MEMORICE", self.f_md, YELLOW, WIDTH // 2, 36, center=True)
            lines = [
                "1. Encuentra los 6 pares iguales.",
                "2. Recuerda donde esta cada figura.",
                "3. Completa en menos intentos!",
                "",
                "CONTROLES:",
                "Cruceta (Flechas): Mover cursor",
                "Boton A (Z): Voltear carta",
                "SELECT (Esc): Volver al menu",
            ]

        for idx, line in enumerate(lines):
            col = CYAN if line == "CONTROLES:" else WHITE
            draw_text(self.screen, line, self.f_sm, col, 34, 58 + idx * 16)

        draw_text(self.screen, "[A / Z] Empezar     [B / X] Atras", self.f_sm, GREEN, WIDTH // 2, 206, center=True)

    def draw_simon(self):
        self.screen.fill(BLACK)
        pygame.draw.rect(self.screen, NAVY, (0, 0, WIDTH, 26))
        draw_text(self.screen, f"RONDA: {len(self.simon_seq)}", self.f_sm, YELLOW, 12, 7)
        draw_text(self.screen, f"RECORD: {self.simon_best}", self.f_sm, CYAN, 235, 7)

        if self.simon_phase == "SHOW":
            msg, mcol = "Observa la secuencia...", CYAN
        elif self.simon_phase == "INPUT":
            msg, mcol = f"Tu turno ({self.simon_player_idx}/{len(self.simon_seq)})", GREEN
        elif self.simon_phase == "SUCCESS_WAIT":
            msg, mcol = "¡Excelente!", YELLOW
        else:
            msg, mcol = "¡Ups! Presiona A(Z) para reintentar", RED
        draw_text(self.screen, msg, self.f_sm, mcol, WIDTH // 2, 38, center=True)

        for i, pad in enumerate(self.simon_pads):
            lit = (self.simon_active_pad == i)
            col = pad["on"] if lit else pad["off"]
            pygame.draw.rect(self.screen, col, pad["rect"], border_radius=8)
            pygame.draw.rect(self.screen, WHITE if lit else GRAY, pad["rect"], 2, border_radius=8)
            draw_text(self.screen, pad["dir"], self.f_sm, WHITE, pad["rect"].centerx, pad["rect"].centery - 7, center=True)
            draw_text(self.screen, pad["note"], self.f_sm, WHITE, pad["rect"].centerx, pad["rect"].centery + 8, center=True)

        draw_text(self.screen, "START(Espacio): Pausa   SELECT(Esc): Menu", self.f_sm, GRAY, WIDTH // 2, 226, center=True)

    def draw_memorice(self):
        self.screen.fill(BLACK)
        pygame.draw.rect(self.screen, NAVY, (0, 0, WIDTH, 26))
        pairs = len(self.mem_matched) // 2
        draw_text(self.screen, f"PARES: {pairs}/6", self.f_sm, GREEN, 12, 7)
        draw_text(self.screen, f"INTENTOS: {self.mem_moves}", self.f_sm, YELLOW, 225, 7)

        shape_colors = [RED, CYAN, YELLOW, GREEN, PURPLE, ORANGE]
        card_w, card_h = 58, 52
        gap_x, gap_y = 10, 8
        start_x, start_y = 29, 34

        for row in range(3):
            for col in range(4):
                idx = row * 4 + col
                x = start_x + col * (card_w + gap_x)
                y = start_y + row * (card_h + gap_y)
                rect = pygame.Rect(x, y, card_w, card_h)

                revealed = (idx in self.mem_matched) or (idx in self.mem_flipped)
                if revealed:
                    bg = (30, 55, 45) if idx in self.mem_matched else DARK_CARD
                    pygame.draw.rect(self.screen, bg, rect, border_radius=6)
                    pygame.draw.rect(self.screen, GREEN if idx in self.mem_matched else CYAN, rect, 2, border_radius=6)
                    sid = self.mem_cards[idx]
                    draw_shape_icon(self.screen, sid, rect.centerx, rect.centery, 28, shape_colors[sid])
                else:
                    pygame.draw.rect(self.screen, NAVY, rect, border_radius=6)
                    pygame.draw.rect(self.screen, BLUE, rect, 1, border_radius=6)
                    draw_text(self.screen, "?", self.f_lg, GRAY, rect.centerx, rect.centery, center=True)

                if [col, row] == self.mem_cursor and not self.mem_win:
                    pygame.draw.rect(self.screen, YELLOW, rect.inflate(4, 4), 2, border_radius=7)

        if self.mem_win:
            pygame.draw.rect(self.screen, (15, 25, 40), (35, 86, 250, 68), border_radius=8)
            pygame.draw.rect(self.screen, YELLOW, (35, 86, 250, 68), 2, border_radius=8)
            draw_text(self.screen, "¡TABLERO COMPLETADO!", self.f_md, YELLOW, WIDTH // 2, 108, center=True)
            draw_text(self.screen, f"Total intentos: {self.mem_moves}  |  A(Z): Jugar", self.f_sm, WHITE, WIDTH // 2, 132, center=True)

        draw_text(self.screen, "A(Z): Voltear   START: Pausa   SELECT: Menu", self.f_sm, GRAY, WIDTH // 2, 226, center=True)

    def draw_pause_overlay(self):
        overlay = pygame.Surface((WIDTH, HEIGHT), pygame.SRCALPHA)
        overlay.fill((0, 0, 0, 175))
        self.screen.blit(overlay, (0, 0))
        pygame.draw.rect(self.screen, NAVY, (60, 80, 200, 80), border_radius=8)
        pygame.draw.rect(self.screen, YELLOW, (60, 80, 200, 80), 2, border_radius=8)
        draw_text(self.screen, "JUEGO EN PAUSA", self.f_md, YELLOW, WIDTH // 2, 106, center=True)
        draw_text(self.screen, "START (Espacio): Continuar", self.f_sm, WHITE, WIDTH // 2, 134, center=True)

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
            elif self.state == "MENU":
                self.draw_menu()
            elif self.state == "INSTRUCTIONS":
                self.draw_instructions()
            elif self.state == "GAME_SIMON":
                self.draw_simon()
            elif self.state == "GAME_MEMORICE":
                self.draw_memorice()

            if self.paused:
                self.draw_pause_overlay()

            scaled = pygame.transform.scale(self.screen, (WIDTH * SCALE, HEIGHT * SCALE))
            self.window.blit(scaled, (0, 0))
            pygame.display.flip()
            self.clock.tick(FPS)


if __name__ == "__main__":
    KidboxConsole().run()