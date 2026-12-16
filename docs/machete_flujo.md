# Guía de Flujo de Trabajo y Machete de Terminal

Guía práctica pensada para retomar el proyecto rápido o explicar desde cero cómo agregar un nuevo módulo de prueba, compilarlo en ESP-IDF/PlatformIO y mantener al día la documentación.

---

## 1. Flujo paso a paso para crear y correr un nuevo test

Cada vez que quieras probar un componente nuevo (por ejemplo, el amplificador `audio` o el `joystick`), seguí siempre estos **5 pasos en orden**:

1. **Declarar los pines en `MODULE_TEST_CM/src/pins.h`:**
   Agregá las macros `#define PIN_...` con los GPIOs que vas a cablear. Verificá que ningún pin choque con los ya ocupados (9 al 14).
2. **Crear el par de archivos en `MODULE_TEST_CM/src/tests/`:**
   * `test_<modulo>.h`: declara la función única `void test_<modulo>_run(void);` con *include guards* (`#ifndef ... #define ... #endif`).
   * `test_<modulo>.c`: incluye `"test_<modulo>.h"`, `"pins.h"` y los drivers nativos de ESP-IDF. Mantené las funciones auxiliares como `static`.
3. **Registrar el `.c` en `MODULE_TEST_CM/src/CMakeLists.txt`:**
   Sumá `"tests/test_<modulo>.c"` a la lista `SRCS`. Si omitís este paso, el compilador dará error de *undefined reference*.
4. **Habilitarlo en `MODULE_TEST_CM/src/main.c`:**
   * Agregá `#include "tests/test_<modulo>.h"` arriba.
   * Cambiá `#define ACTIVE_TEST` al ID correspondiente (`TEST_AUDIO`, `TEST_JOYSTICK`, etc.).
5. **Compilar, flashear y monitorear:**
   Guardá todos los archivos en VS Code (`Ctrl + K` y luego `S`), abrí la terminal dentro de `MODULE_TEST_CM` y ejecutá `pio run -t upload -t monitor`.

---

## 2. Configuración clave para ESP32-S3-N16R8 (16 MB Flash + 8 MB PSRAM)

Para evitar el warning `Flash memory size mismatch` y habilitar los 8 MB de PSRAM:

* **`MODULE_TEST_CM/platformio.ini`:**
  ```ini
  [env:esp32-s3-devkitc-1]
  platform = espressif32
  board = esp32-s3-devkitc-1
  framework = espidf
  monitor_speed = 115200
  board_upload.flash_size = 16MB

## 3. Machete de comandos de terminal (Windows Powershell)

1. **`Activar el entorno virtual`: (aparece el prefijo "(penv)" en la consola) ** 
    ```& "$env:USERPROFILE\.platformio\penv\Scripts\Activate.ps1"

2. ** Si Windows bloquea scripts (ExecutionPolicy), ejecutar una única vez:
Set-ExecutionPolicy -ExecutionPolicy RemoteSigned -Scope CurrentUser

3. ** Alternativa rápida solo para la sesión actual (sin activar script):
$env:Path += ";$env:USERPROFILE\.platformio\penv\Scripts"

cd C:\Repos\Caja_musical_arg\MODULE_TEST_CM

4. Solo compilar (verifica errores sin tocar la placa)
pio run

5. Compilar y subir firmware a la ESP32-S3
pio run -t upload

6. Abrir solo el monitor serial (salir con Ctrl + C)
pio device monitor

7. Todo en uno: compilar + subir + abrir monitor serial
pio run -t upload -t monitor

8.  Limpiar compilación vieja si CMake queda desactualizado
pio run -t clean

# Ver puerto COM conectado (ajustar COM11 si cambió)
pio device list

# Confirmar tamaño físico real de memoria Flash (debe decir 16MB)
esptool.py --port COM11 flash_id


cd C:\Repos\Caja_musical_arg

# Levanta servidor local en [http://127.0.0.1:8000](http://127.0.0.1:8000) (se recarga solo al guardar .md)
mkdocs serve

# Compilar sitio estático en carpeta site/ para verificar que no haya links rotos
mkdocs build


# Ver qué archivos cambiaron o son nuevos
git status

# Agregar documentación y cambios del proyecto
git add mkdocs.yml docs/

# Crear commit descriptivo
git commit -m "docs: crear estructura MkDocs con informes RC522, LED ring y machete"

# Subir a GitHub
git push

---

## 6. Verificación local y subida a GitHub

Una vez pegados los contenidos en cada archivo:

1. **Verificá el sitio localmente** desde `C:\Repos\Caja_musical_arg`:
   ```powershell
   mkdocs serve# Guía de Flujo de Trabajo y Machete de Terminal

Guía práctica pensada para retomar el proyecto rápido o explicar desde cero cómo agregar un nuevo módulo de prueba, compilarlo en **ESP-IDF / PlatformIO** y mantener al día la documentación.

---

## 1. Flujo paso a paso para crear y correr un nuevo test

Cada vez que quieras probar un componente nuevo (por ejemplo, el amplificador `audio` o el `joystick`), seguí estos **5 pasos en orden**:

1. **Declarar los pines en `MODULE_TEST_CM/src/pins.h`**
    * Agregá las macros `#define PIN_...` con los GPIOs que vas a cablear.
    * Verificá que ningún pin choque con los ya ocupados (`GPIO 9` al `GPIO 14`).

2. **Crear el par de archivos en `MODULE_TEST_CM/src/tests/`**
    * `test_<modulo>.h`: declara la función pública `void test_<modulo>_run(void);` protegida con *include guards* (`#ifndef ... #define ... #endif`).
    * `test_<modulo>.c`: incluye `"test_<modulo>.h"`, `"pins.h"` y los drivers nativos de ESP-IDF. Mantené las funciones auxiliares como `static`.

3. **Registrar el `.c` en `MODULE_TEST_CM/src/CMakeLists.txt`**
    * Sumá `"tests/test_<modulo>.c"` a la lista `SRCS`. Si omitís este paso, el compilador dará error de *undefined reference*.

4. **Habilitar el test en `MODULE_TEST_CM/src/main.c`**
    * Agregá `#include "tests/test_<modulo>.h"` al inicio del archivo.
    * Cambiá `#define ACTIVE_TEST` al ID correspondiente (`TEST_AUDIO`, `TEST_JOYSTICK`, etc.).

5. **Compilar, flashear y monitorear**
    * Guardá todos los archivos en VS Code (`Ctrl + K` y luego `S`).
    * Desde la terminal dentro de `MODULE_TEST_CM/`, ejecutá `pio run -t upload -t monitor`.

---

## 2. Configuración clave para ESP32-S3-N16R8

Para evitar el warning `Flash memory size mismatch` y habilitar los **16 MB de Flash** y **8 MB de PSRAM Octal**:

### `MODULE_TEST_CM/platformio.ini`

```ini
[env:esp32-s3-devkitc-1]
platform = espressif32
board = esp32-s3-devkitc-1
framework = espidf
monitor_speed = 115200
board_upload.flash_size = 16MB
```

### `MODULE_TEST_CM/sdkconfig.defaults`

```ini
CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y
CONFIG_ESPTOOLPY_FLASHSIZE="16MB"
CONFIG_SPIRAM=y
CONFIG_SPIRAM_MODE_OCT=y
CONFIG_SPIRAM_SPEED_80M=y
```

> **Regla con `sdkconfig`:** Si editás `sdkconfig.defaults`, borrá el archivo generado `sdkconfig.esp32-s3-devkitc-1` antes de correr `pio run` para que ESP-IDF regenere la configuración limpia.

---

## 3. Machete de comandos (Windows PowerShell)

### A. Entorno virtual de PlatformIO (`penv`)

Si la terminal común de VS Code dice que no reconoce el comando `pio`, activá el entorno virtual de PlatformIO:

```powershell
# Activar el entorno virtual (aparece el prefijo "(penv)" en la consola)
& "$env:USERPROFILE\.platformio\penv\Scripts\Activate.ps1"
```

| Situación | Comando |
| :--- | :--- |
| Windows bloquea scripts (`ExecutionPolicy`, solo una vez) | `Set-ExecutionPolicy -ExecutionPolicy RemoteSigned -Scope CurrentUser` |
| Habilitar `pio` rápido solo en la sesión actual (sin script) | `$env:Path += ";$env:USERPROFILE\.platformio\penv\Scripts"` |

---

### B. Compilar, subir y depurar con PlatformIO

Primero posicionate en la carpeta del proyecto de pruebas:

```powershell
cd C:\Repos\Caja_musical_arg\MODULE_TEST_CM
```

| Acción | Comando |
| :--- | :--- |
| Solo compilar (verifica errores sin tocar la placa) | `pio run` |
| Compilar y subir firmware a la ESP32-S3 | `pio run -t upload` |
| Abrir solo el monitor serial (salir con `Ctrl + C`) | `pio device monitor` |
| **Todo en uno:** compilar + subir + abrir monitor | `pio run -t upload -t monitor` |
| Limpiar compilación vieja si CMake queda desactualizado | `pio run -t clean` |

---

### C. Diagnóstico de puerto y memoria Flash (`esptool.py`)

Con `(penv)` activo, estos comandos permiten inspeccionar la placa directamente:

| Acción | Comando |
| :--- | :--- |
| Ver qué puerto `COM` asignó Windows | `pio device list` |
| Verificar tamaño físico real de la Flash (debe decir `16MB`) | `esptool.py --port COM11 flash_id` |

> **Tip si se traba en `Connecting...`:** Asegurate de usar el puerto **`USB`** de la ESP32-S3 (no `UART`), o mantené apretado **`BOOT`**, tocá y soltá **`RST`**, y recién ahí soltá **`BOOT`**.

---

## 4. Documentación (MkDocs) y subida a GitHub

Todos estos comandos se ejecutan desde la raíz del repositorio:

```powershell
cd C:\Repos\Caja_musical_arg
```

### Previsualizar y compilar MkDocs

| Acción | Comando |
| :--- | :--- |
| Levantar servidor local en `[http://127.0.0.1:8000](http://127.0.0.1:8000)` (recarga automática) | `mkdocs serve` |
| Compilar sitio estático en `site/` para validar enlaces | `mkdocs build` |
| Ignorar `site/` en Git (una sola vez) | `Add-Content .gitignore "`nsite/"` |

### Guardar y subir cambios a GitHub

```powershell
# 1. Revisar archivos modificados o nuevos
git status

# 2. Agregar documentación y archivos del proyecto
git add mkdocs.yml docs/ .gitignore

# 3. Crear commit descriptivo
git commit -m "docs: actualizar documentación MkDocs y machete de flujo"

# 4. Subir a GitHub
git push
```