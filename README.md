# Sistema de Ficheros en C

Implementación completa de un sistema de ficheros tipo UNIX en C para la asignatura **Sistemas Operativos** (2º curso del Grado en Ingeniería Informática). El proyecto simula el funcionamiento interno de un sistema de archivos real sobre un fichero regular que actúa como dispositivo virtual: superbloque, mapa de bits, array de inodos, bloques de datos, jerarquía de directorios, enlaces duros y acceso concurrente protegido mediante semáforos.

Se trató de una práctica extensas, desarrollada de forma incremental a lo largo de **13 niveles**, cada uno construido sobre el anterior, con la contribución de los tres alumnos mencionados a continuación.

## Contexto académico

- **Asignatura**: Sistemas Operativos
- **Curso**: 2º
- **Grado**: Ingeniería Informática
- **Autores**: Antoni Jaume, Juan Marí, Antonio Marí

## Descripción general

El sistema de ficheros se monta sobre un fichero regular (habitualmente llamado `disco`), que actúa como dispositivo virtual. Internamente se organiza con la estructura clásica de un FS tipo ext2:

- **Superbloque**: metadatos globales del sistema (posición de las regiones, contadores de bloques e inodos libres).
- **Mapa de bits**: un bit por bloque para indicar ocupación.
- **Array de inodos**: un inodo por cada fichero o directorio.
- **Bloques de datos**: donde se almacena la información y las entradas de directorio.
- **Inodos con punteros directos e indirectos** (simple, doble y triple), lo que permite manejar ficheros de hasta ~16 GB lógicos.

Se implementan además operaciones completas de alto nivel (crear, listar, leer, escribir, enlazar, borrar, truncar, mover, copiar, renombrar, cambiar permisos), una **caché de directorios**, **semáforos POSIX** para exclusión mutua y un banco de pruebas con **simulación concurrente** y **verificación** de integridad.

## Estructura del repositorio

| Archivo | Nivel | Descripción |
|---|---|---|
| `bloques.c/h` | 1, 11 | Capa de bloques: montaje/desmontaje del dispositivo (`bmount`, `bumount`) y lectura/escritura de bloques (`bread`, `bwrite`). Incluye los wrappers `mi_waitSem`/`mi_signalSem`. |
| `ficheros_basico.c/h` | 2, 3, 4, 6 | Superbloque, mapa de bits, array de inodos, reserva/liberación, traducción de bloques lógicos a físicos y liberación recursiva. |
| `ficheros.c/h` | 5, 6 | Operaciones a nivel de inodo: `mi_write_f`, `mi_read_f`, `mi_chmod_f`, `mi_stat_f`, `mi_truncar_f`. |
| `directorios.c/h` | 7, 8, 9, 10 | Rutas, búsqueda de entradas, creación, listado, lectura/escritura por ruta, enlaces y borrado. |
| `semaforo_mutex_posix.c/h` | 11 | Semáforo POSIX para exclusión mutua. |
| `simulacion.c/h` | 12 | Simulación de accesos concurrentes. |
| `verificacion.c/h` | 13 | Verificación de la simulación y generación de informe. |
| `mi_mkfs.c` | 1, 2, 3 | Formatea el dispositivo virtual. |
| `mi_mkdir.c`, `mi_touch.c` | 8 | Creación de directorios y ficheros. |
| `mi_ls.c` | 8 | Listado de directorios (con `-l` para información extendida). |
| `mi_cat.c`, `mi_escribir.c`, `mi_escribir_varios.c` | 9 | Lectura y escritura a través de rutas. |
| `mi_link.c`, `mi_rm.c`, `mi_rmdir.c`, `mi_rm_r.c` | 10 | Enlaces duros y borrado (simple y recursivo). |
| `mi_chmod.c`, `mi_stat.c` | 8 | Cambio de permisos y estadísticas por ruta. |
| `mi_mv.c`, `mi_cp.c`, `mi_rn.c` | Opc. | Mover, copiar (recursivo) y renombrar. |
| `leer.c`, `leer_sf.c` | 2, 3, 5 | Utilidades de lectura de bajo nivel y del superbloque. |
| `truncar.c`, `permitir.c` | 6, 5 | Truncado por inodo y cambio de permisos. |
| `escribir.c` | 5 | Pruebas de escritura en distintos offsets (directos, indirectos, etc.). |
| `prueba_cache_tabla.c` | Opc. | Prueba de la caché de directorios (FIFO / LRU). |
| `*.sh` | Varios | Scripts de prueba (proporcionados por la profesora). |
| `Makefile` | - | Compilación del proyecto. |
| `texto2.txt` | - | Texto de ejemplo para pruebas. |

## Los 13 niveles del proyecto

### Nivel 1 - Capa de bloques
Implementación del acceso al dispositivo virtual como un fichero regular:
- `bmount`, `bumount`: montar/desmontar el dispositivo.
- `bwrite`, `bread`: escritura/lectura de bloques de tamaño fijo (`BLOCKSIZE = 1024`).
- `mi_mkfs.c`: formatea el dispositivo escribiendo ceros en todos los bloques.

### Nivel 2 - Metadatos globales
Estructuras e inicialización:
- `tamMB`, `tamAI`: cálculo del tamaño del mapa de bits y del array de inodos.
- `initSB`: inicializa el superbloque.
- `initMB`: inicializa el mapa de bits marcando los bloques de metadatos como ocupados.
- `initAI`: encadena todos los inodos libres en una lista enlazada.

### Nivel 3 - Bloques e inodos
- `escribir_bit`, `leer_bit`: manipulación directa de bits del mapa de bits.
- `reservar_bloque`, `liberar_bloque`: gestión de bloques libres.
- `escribir_inodo`, `leer_inodo`: acceso a inodos concretos dentro del array.
- `reservar_inodo`: reserva el primer inodo libre e inicializa sus campos.
- `mi_mkfs.c` reserva además el inodo raíz.

### Nivel 4 - Traducción de bloques lógicos
- `traducir_bloque_inodo` (con auxiliares `obtener_indice` y `obtener_nRangoBL`): traduce un número de bloque lógico de un inodo a su bloque físico, gestionando punteros directos, indirectos simples, dobles y triples, y reservando bloques intermedios cuando es necesario.

### Nivel 5 - Operaciones por inodo
- `mi_write_f`, `mi_read_f`: lectura/escritura preservando datos parciales en los bloques.
- `mi_chmod_f`, `mi_stat_f`: cambio de permisos y estadísticas.
- Programas de prueba: `escribir.c` (offsets en cada rango de punteros), `leer.c`, `permitir.c`.

### Nivel 6 - Liberación y truncado
- `liberar_bloques_inodo` (algoritmo recursivo optimizado con saltos para minimizar `bread`/`bwrite`).
- `liberar_inodo`.
- `mi_truncar_f` y `truncar.c`.

### Nivel 7 - Rutas y directorios
- `extraer_camino`: separa la ruta en segmento inicial y resto.
- `buscar_entrada`: recorrido recursivo del árbol de directorios, con modo consulta/escritura y códigos de error detallados (`ERROR_CAMINO_INCORRECTO`, `ERROR_PERMISO_LECTURA`, etc.).

### Nivel 8 - Operaciones de directorio
- `mi_creat`, `mi_dir`, `mi_chmod`, `mi_stat`.
- Programas: `mi_mkdir`, `mi_touch`, `mi_ls` (con `-l`), `mi_chmod`, `mi_stat`.

### Nivel 9 - I/O por ruta
- `mi_write`, `mi_read`: capa de directorios sobre `mi_write_f`/`mi_read_f`.
- Programas: `mi_escribir`, `mi_cat`.

### Nivel 10 - Enlaces y borrado
- `mi_link`: enlaces duros (incremento de `nlinks`).
- `mi_unlink`: borrado de entradas, con liberación del inodo cuando `nlinks` llega a 0.
- Programas: `mi_link`, `mi_rm`, `mi_rmdir`, `mi_rm_r` y scripts de prueba (`copiar.sh`, `mover.sh`, `renombrar.sh`, `borrar_recursivo.sh`).

### Nivel 11 - Exclusión mutua
- Semáforo POSIX (`sem_open`, `sem_wait`, `sem_post`, `sem_unlink`) encapsulado en `semaforo_mutex_posix.c`.
- Wrappers `mi_waitSem`/`mi_signalSem` en `bloques.c` con contador `inside_sc` para evitar anidamientos.
- Protección de las operaciones críticas del sistema de ficheros (`mi_creat`, `mi_write`, `mi_read`, `mi_link`, `mi_unlink`, `mi_write_f`, `mi_read_f`, `mi_chmod_f`).

### Nivel 12 - Simulación concurrente
- `simulacion.c`: crea un directorio `simul_aaaammddhhmmss/` y lanza `NUMPROCESOS = 100` procesos hijos. Cada hijo crea `proceso_<pid>/prueba.dat` y realiza `NUMESCRITURAS = 50` escrituras de un `struct REGISTRO` en posiciones aleatorias.
- Uso de `fork`, `signal(SIGCHLD, reaper)` y `pause` para sincronización padre-hijo.

### Nivel 13 - Verificación
- `verificacion.c`: recorre el directorio de simulación y todos los `prueba.dat`, valida las escrituras registradas por cada PID y genera un informe (`informe.txt`) con:
  - primera y última escritura,
  - menor y mayor posición,
  - número de escrituras validadas.

## Mejoras opcionales implementadas

Más allá del mínimo exigido, se añadieron las siguientes mejoras:

- **`mi_ls -l`**: muestra tipo, permisos, mtime y `tamEnBytesLog` de cada entrada.
- **`mi_ls` para ficheros**: se puede listar la información de un fichero concreto, no solo de directorios.
- **Colores en `mi_ls` / `mi_dir`**: diferenciación visual de ficheros y directorios.
- **Buffer de entradas** en `buscar_entrada` y `mi_dir`: lectura por bloques completos de entradas en lugar de una a una (configurable mediante flag en `buscar_entrada`).
- **Caché de directorios**: implementación de tres políticas seleccionables mediante `USARCACHE`:
  - `1`: última lectura/escritura.
  - `2`: tabla FIFO.
  - `3`: tabla LRU (con timestamps).
- **Nuevos comandos**: `mi_touch.c`, `mi_rmdir.c`.
- **Operaciones avanzadas**: `mi_mv.c`, `mi_rm_r.c`, `mi_rn.c`, `mi_cp.c`, junto con sus funciones asociadas en `directorios.c` (`mi_mover`, `mi_unlink_recursivo`, `mi_unlink_entrada`, `mi_renombrar`, `mi_cp_f`, `mi_cp`).
- **Liberación recursiva optimizada** de bloques indirectos, con saltos para minimizar `bread`/`bwrite`.

## Compilación

```bash
make
```

Genera los ejecutables en el directorio raíz.

Para limpiar:

```bash
make clean
```

## Ejecución

### 1. Formatear el dispositivo virtual

```bash
./mi_mkfs disco 100000
```

Crea un dispositivo `disco` con 100.000 bloques (25.000 inodos por defecto, heurística `nbloques / 4`).

### 2. Scripts de prueba

Los scripts `scripte1.sh`, `scripte2.sh` y `scripte3.sh` automatizan las pruebas de los distintos niveles y fueron **proporcionados por el profesorado de la asignatura**:

- **`scripte1.sh`**: pruebas de niveles 1-6 (bloques, superbloque, inodos, traducción, escritura/lectura, truncado).
- **`scripte2.sh`**: pruebas de niveles 8-10 (directorios, permisos, enlaces, borrado, directorios con múltiples bloques).
- **`scripte3.sh`**: ejecuta `simulacion` y `verificacion` (niveles 12 y 13) y muestra el informe resultante.

Para ejecutar:

```bash
./scripte1.sh
./scripte2.sh
./scripte3.sh
```

### 3. Otros scripts de prueba

- `estructura.sh`: crea un árbol de directorios de ejemplo con ficheros y contenido en distintos offsets.
- `copiar.sh`, `mover.sh`, `renombrar.sh`, `borrar_recursivo.sh`: pruebas de las funcionalidades opcionales.
- `prueba_cache_tabla.c`: prueba de la caché de directorios (FIFO/LRU).

### 4. Ejemplo manual

```bash
./mi_mkfs disco 100000
./mi_mkdir disco 6 /dir1/
./mi_touch disco 6 /dir1/fichero
./mi_escribir disco /dir1/fichero "Hola mundo" 0
./mi_cat disco /dir1/fichero
./mi_ls -l disco /dir1/
```