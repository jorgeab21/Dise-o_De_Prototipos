# Simulador KIDBOX

Simula la consola en el computador para probar la interfaz sin la placa: pantalla de 320 × 240 escalada × 3 y los 8 botones en el teclado.

```
pip install -r requirements.txt
python kidbox_sim.py
```

El mapeo de teclas está al principio de [`kidbox_sim.py`](kidbox_sim.py).

Es una réplica en Python escrita a mano, no ejecuta el firmware de [`../Firmware_KIDBOX/`](../Firmware_KIDBOX/). Sirve para revisar la navegación y la apariencia; el comportamiento final hay que confirmarlo en la consola.
