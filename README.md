# Ivan Tamagotchi 🛸

Mascota virtual para **ESP32-2432S028R (Cheap Yellow Display / CYD)**. Ivan es un pequeño alien que puedes alimentar, entretener, limpiar y poner a dormir. Guarda sus estadísticas en la memoria flash para conservar el progreso al reiniciar.

## Funciones
- Mascota alienígena animada, con tres etapas visuales de evolución.
- Estadísticas: hambre, felicidad, energía y limpieza.
- Acciones táctiles: comida, jugar, limpiar y dormir/despertar.
- El paso del tiempo afecta a las estadísticas y la edad.
- Progreso y estado guardados con ESP32 Preferences.
- Interfaz 320×240 en horizontal, con colores y botones grandes.

## Hardware
- ESP32-2432S028R, pantalla TFT 2.8" ILI9341.
- Táctil resistivo XPT2046.
- Pines habituales CYD: TFT SCLK 14, MOSI 13, MISO 12, CS 15, DC 2, backlight 21; táctil CS 33 e IRQ 36.

> Hay revisiones/clones de CYD con pequeñas diferencias. Si la pantalla o el táctil no responden, comprueba el pinout de tu placa antes de cambiar el código. La calibración táctil incluida es aproximada.

## Compilar y cargar
1. Instala Visual Studio Code y PlatformIO.
2. Abre esta carpeta como proyecto PlatformIO.
3. Conecta la placa por USB y selecciona el puerto serie correcto.
4. Ejecuta **Build** y después **Upload**.
5. Abre el monitor serie a 115200 baudios si necesitas comprobar el arranque.

## Controles
- **COMIDA**: reduce el hambre.
- **JUGAR**: aumenta felicidad, consume energía.
- **LIMPIAR**: mejora higiene.
- **DORMIR**: alterna entre dormir y despertar.

La evolución también progresa con la edad y la experiencia. Este proyecto es independiente: no modifica ni depende de NerdMiner.
