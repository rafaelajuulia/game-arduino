import time
import serial
from pynput import keyboard

PORTA = "COM3"  # ajuste: no Windows é COMx; no Linux/Mac algo como /dev/ttyUSB0 ou /dev/cu.usbmodem...
BAUD = 9600

arduino = serial.Serial(PORTA, BAUD)
time.sleep(2)  # o Arduino reinicia ao abrir a porta serial

TECLAS_ESPECIAIS = {
    keyboard.Key.up: b"W",
    keyboard.Key.down: b"S",
    keyboard.Key.left: b"A",
    keyboard.Key.right: b"D",
}

# Teclas WASD (enviam a si mesmas)
TECLAS_LETRAS = {
    "w": b"W",
    "s": b"S",
    "a": b"A",
    "d": b"D",
}

def ao_pressionar(tecla):
    if tecla in TECLAS_ESPECIAIS:
        arduino.write(TECLAS_ESPECIAIS[tecla])
    elif tecla == keyboard.Key.esc:
        return False  # ESC encerra o script
    elif hasattr(tecla, "char") and tecla.char:
        letra = tecla.char.lower()  # funciona mesmo com Caps Lock ligado
        if letra in TECLAS_LETRAS:
            arduino.write(TECLAS_LETRAS[letra])

print("Use as setas ou W A S D para jogar. ESC para sair.")
with keyboard.Listener(on_press=ao_pressionar) as listener:
    listener.join()

arduino.close()