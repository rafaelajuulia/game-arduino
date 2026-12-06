import threading
import time
import serial
from pynput import keyboard

PORTA = "/dev/ttyACM0"  # ajuste: no Windows é COMx; no Linux/Mac algo como /dev/ttyUSB0 ou /dev/cu.usbmodem...
BAUD = 9600

# timeout=1 faz o readline() da telemetria voltar a cada 1 s, para a thread poder encerrar
arduino = serial.Serial(PORTA, BAUD, timeout=1)
time.sleep(2)  # o Arduino reinicia ao abrir a porta serial

# Setas do teclado e ESPAÇO (pausa)
TECLAS_ESPECIAIS = {
    keyboard.Key.up: b"W",
    keyboard.Key.down: b"S",
    keyboard.Key.left: b"A",
    keyboard.Key.right: b"D",
    keyboard.Key.space: b"P",
}

# Teclas WASD e P (pausa) - enviam a si mesmas
TECLAS_LETRAS = {
    "w": b"W",
    "s": b"S",
    "a": b"A",
    "d": b"D",
    "p": b"P",
}

rodando = True

def ao_pressionar(tecla):
    if tecla in TECLAS_ESPECIAIS:
        arduino.write(TECLAS_ESPECIAIS[tecla])
    elif tecla == keyboard.Key.esc:
        return False  # ESC encerra o script
    elif hasattr(tecla, "char") and tecla.char:
        letra = tecla.char.lower()  # funciona mesmo com Caps Lock ligado
        if letra in TECLAS_LETRAS:
            arduino.write(TECLAS_LETRAS[letra])

def ler_telemetria():
    # Mostra no terminal as linhas de telemetria que o Arduino envia a cada 1 s.
    # (Assim não precisa abrir o Monitor Serial, que ocuparia a porta.)
    while rodando:
        try:
            linha = arduino.readline().decode(errors="ignore").strip()
        except (serial.SerialException, OSError):
            break
        if linha:
            print("[arduino]", linha)

threading.Thread(target=ler_telemetria, daemon=True).start()

print("Use as setas ou W A S D para jogar. ESPAÇO ou P pausa. ESC para sair.")
with keyboard.Listener(on_press=ao_pressionar) as listener:
    listener.join()

rodando = False
arduino.close()