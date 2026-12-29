# vMAR.LSS.Vision

**Biblioteca C23 para convertir texto presente en imágenes en documentos lingüísticos con evidencia geométrica.**

[English](README.en.md) · [Repositorio vMAR](https://github.com/RubenMoreValencia)

vMAR.LSS.Vision integra el procesamiento de imágenes, el reconocimiento de
glifos y el análisis lingüístico del ecosistema vMAR. Recibe vistas de píxeles
en escala de grises, reconstruye texto impreso en español y conserva las
posiciones de los glifos, las alternativas visuales y las correcciones léxicas.
La API documental permite obtener tokens, dependencias y relaciones
semánticas candidatas con intervalos de evidencia en bytes UTF-8.

## Capacidades

| Área | Funcionalidad |
|---|---|
| Segmentación | Otsu y Sauvola, componentes conectados, agrupación de palabras y evaluación de cortes de glifos unidos. |
| Tipografía | Características de línea y clasificación de familias tipográficas con posibilidad de rechazo. |
| Reconocimiento | Descriptores Natural64 de vMAR.Image y modelos de centroides de vMAR.Prototypes, con candidatos Top-K. |
| Proyección | Proyección MLP experimental opcional, con comparación frente a la línea base. |
| Léxico | Búsqueda por haz y puntuación visual-léxica con recursos españoles de vMAR.LSS.ES y vMAR.LSS.Lexico. |
| Documento | Tokens y dependencias en vMAR.LSS; relaciones candidatas, polaridad y modalidad mediante vMAR.LSS.PLN. |
| Evaluación | CER, WER, cobertura, ablación visual-léxica y bootstrap pareado por documento. |

## Arquitectura y dependencias

Las flechas continuas indican uso de bibliotecas. La flecha discontinua
identifican las rutas opcionales de MLP y del adaptador documental. Este último se activa con
`VMAR_LV_WITH_LEXICO`.

```mermaid
flowchart TD
  V["vMAR.LSS.Vision"] --> I["vMAR.Image"]
  V --> P["vMAR.Prototypes"]
  V -.-> M["vMAR.MLP · opcional"]
  V -.-> D["Adaptador documental"]
  D --> L["vMAR.LSS"]
  D --> N["vMAR.LSS.PLN"]
  N --> X["vMAR.LSS.Lexico"]
  X --> E["vMAR.LSS.ES"]
  E --> L
```

| Biblioteca | Papel en Vision |
|---|---|
| [vMAR.Image](https://github.com/RubenMoreValencia/vMAR.Image) | Extracción de descriptores visuales. |
| [vMAR.Prototypes](https://github.com/RubenMoreValencia/vMAR.Prototypes) | Ajuste de centroides, distancias y calibración. |
| [vMAR.MLP](https://github.com/RubenMoreValencia/vMAR.MLP) | Proyección experimental opcional. |
| [vMAR.LSS](https://github.com/RubenMoreValencia/vMAR.LSS) | Documento, tokens, dependencias y relaciones. |
| [vMAR.LSS.Lexico](https://github.com/RubenMoreValencia/vMAR.LSS.Lexico) | Resolución y análisis léxico. |
| [vMAR.LSS.ES](https://github.com/RubenMoreValencia/vMAR.LSS.ES) | Recursos lingüísticos españoles. |
| [vMAR.LSS.PLN](https://github.com/RubenMoreValencia/vMAR.LSS.PLN) | Análisis sintáctico y semántico candidato. |

## Flujo de procesamiento

```mermaid
flowchart TD
  A["Vista de píxeles"] --> B["Binarización y segmentación"]
  B --> C["Descriptores y candidatos visuales"]
  C --> D["Decodificación léxica"]
  D --> E["Documento LSS y evidencia"]
  E --> F["Análisis PLN opcional"]
  D --> G["Trazas y evaluación"]
```

La ruta automática incluida procesa líneas horizontales. Los límites de
palabra se estiman mediante espacios. El corte de glifos unidos es una
ruta adicional con aceptación por ganancia visual. Las relaciones semánticas
son candidatas y conservan su evidencia textual.

## Compilación

Requisitos comprobados en el desarrollo local — compilador C23, CMake 3.21 o
posterior, Python 3 y paquetes CMake de vMAR.Image y vMAR.Prototypes. Para la
proyección opcional se necesita vMAR.MLP. Los proveedores documentales se
obtienen desde los repositorios públicos mediante las herramientas del
proyecto y el lock de `.providers`. Consulta la configuración local de
proveedores antes de compilar.

```sh
cmake -S . -B build-vision \
  -DCMAKE_C_COMPILER=clang \
  -DCMAKE_BUILD_TYPE=Release \
  -DVMAR_LV_WITH_LEXICO=ON \
  -DVMAR_LV_BUILD_DOCUMENT_BUNDLE=ON
cmake --build build-vision --parallel
ctest --test-dir build-vision --output-on-failure
```

Si los paquetes no se encuentran, indica su prefijo instalado mediante
`-DCMAKE_PREFIX_PATH=/ruta/al/prefijo`. La opción experimental
`-DVMAR_LV_WITH_MLP=ON` requiere el paquete CMake de vMAR.MLP.

## Consumidor C23 instalado

```sh
cmake --install build-vision --prefix "$HOME/.local/vmar-vision"
sh scripts/validate_install.sh build-vision
```

```cmake
find_package(vmar_lss_vision 0.1 CONFIG REQUIRED)
target_link_libraries(mi_app PRIVATE vmar_lss_vision::document)
```

```c
#include <vmar_lss_vision/semantic.h>

int main(int argc, char **argv) {
    if (argc != 2) return 2; /* ruta a resources/es de vMAR.LSS.ES */
    vmar_lv_document_engine *engine = NULL;
    vmar_lss_document *doc = NULL;
    if (vmar_lv_document_open(argv[1], &engine) != VMAR_LV_OK) return 1;
    vmar_lv_status status = vmar_lv_document_semantic(
        engine, "ejemplo", "El sistema mejoraba el agua.", &doc);
    vmar_lss_document_free(doc);
    vmar_lv_document_close(engine);
    return status == VMAR_LV_OK ? 0 : 1;
}
```

La API anterior analiza texto ya transcrito. Para píxeles consulta
`vmar_lss_vision/auto_line.h` y `vmar_lss_vision/touching.h`. El ejemplo de
consumo instalado se encuentra en `examples/installed_consumer/`.

## Experimentos y validación

```sh
python3 scripts/validate_release.py --build build-vision
python3 scripts/release_manifest.py --verify
```

La auditoría comprueba Release, instalación y consumidor externo, y una
compilación separada con ASan/UBSan. Los oráculos R se encuentran en
`reference/R/`. La ruta experimental PGM y el formato de banco están descritos
en [la guía de experimentación](docs/EXPERIMENTO_PGM.md).

El desarrollo local utilizó casos sintéticos y pruebas de contrato. La
evaluación de precisión sobre documentos reales independientes y fuentes
no vistas sigue pendiente. Los hashes permiten comprobar integridad y no
acreditan autenticidad. La versión candidata se identifica en
[RELEASE_ID.json](RELEASE_ID.json).

## Organización

- `include/vmar_lss_vision/` y `src/` — API y motores C23.
- `tests/`, `test_*.c` y `reference/R/` — contratos y referencias independientes.
- `examples/` — consumidores de la API instalada.
- `tools/` y `scripts/` — experimentos, auditoría y distribución.
- `docs/` — alcance, protocolos y expediente local.

Los proveedores fuente se fijan mediante el lock del proyecto. Para una
reconstrucción sin conexión se necesitan también los snapshots verificados
y los paquetes instalados de Image y Prototypes.
