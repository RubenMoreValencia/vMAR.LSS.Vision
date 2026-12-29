# vMAR.LSS.Vision

**C23 library for visual text recognition and traceable linguistic documents.**

[Español](README.md) · [vMAR repositories](https://github.com/RubenMoreValencia)

vMAR.LSS.Vision connects image processing, glyph recognition and linguistic
analysis within the vMAR ecosystem. It accepts grayscale pixel views,
reconstructs printed Spanish text and retains glyph positions, visual
alternatives and lexical corrections. Its document API provides tokens,
candidate dependencies and semantic relations with UTF-8 byte spans.

## Capabilities

| Area | Functionality |
|---|---|
| Segmentation | Otsu and Sauvola, connected components, word grouping and candidate cuts for touching glyphs. |
| Typography | Line features and font-family classification with rejection support. |
| Recognition | Natural64 descriptors from vMAR.Image and centroid models from vMAR.Prototypes, with Top-K candidates. |
| Projection | Optional experimental MLP projection and baseline comparison. |
| Lexicon | Beam search and visual-lexical scoring using Spanish resources from vMAR.LSS.ES and vMAR.LSS.Lexico. |
| Documents | Tokens and dependencies in vMAR.LSS, plus candidate semantic relations, polarity and modality from vMAR.LSS.PLN. |
| Evaluation | CER, WER, coverage, visual-lexical ablation and paired document bootstrap. |

## Architecture and dependencies

Solid arrows show library use. Dashed arrows mark optional MLP
projection and the document adapter. The document adapter is enabled with `VMAR_LV_WITH_LEXICO`.

```mermaid
flowchart TD
  V["vMAR.LSS.Vision"] --> I["vMAR.Image"]
  V --> P["vMAR.Prototypes"]
  V -.-> M["vMAR.MLP · optional"]
  V -.-> D["Document adapter"]
  D --> L["vMAR.LSS"]
  D --> N["vMAR.LSS.PLN"]
  N --> X["vMAR.LSS.Lexico"]
  X --> E["vMAR.LSS.ES"]
  E --> L
```

| Library | Role in Vision |
|---|---|
| [vMAR.Image](https://github.com/RubenMoreValencia/vMAR.Image) | Visual feature extraction. |
| [vMAR.Prototypes](https://github.com/RubenMoreValencia/vMAR.Prototypes) | Centroid fitting, distances and calibration. |
| [vMAR.MLP](https://github.com/RubenMoreValencia/vMAR.MLP) | Optional experimental projection. |
| [vMAR.LSS](https://github.com/RubenMoreValencia/vMAR.LSS) | Documents, tokens, dependencies and relations. |
| [vMAR.LSS.Lexico](https://github.com/RubenMoreValencia/vMAR.LSS.Lexico) | Lexical resolution and analysis. |
| [vMAR.LSS.ES](https://github.com/RubenMoreValencia/vMAR.LSS.ES) | Spanish linguistic resources. |
| [vMAR.LSS.PLN](https://github.com/RubenMoreValencia/vMAR.LSS.PLN) | Candidate syntactic and semantic analysis. |

## Processing flow

```mermaid
flowchart TD
  A["Pixel view"] --> B["Binarization and segmentation"]
  B --> C["Features and visual candidates"]
  C --> D["Lexical decoding"]
  D --> E["LSS document and evidence"]
  E --> F["Optional PLN analysis"]
  D --> G["Traces and evaluation"]
```

The automatic route processes horizontal lines. Word boundaries are estimated
from gaps. A separate touching-glyph route accepts cuts based on visual gain.
Semantic relations remain candidates with textual evidence.

## Build

Development prerequisites include a C23 compiler, CMake 3.21 or newer,
Python 3, and installed CMake packages for vMAR.Image and vMAR.Prototypes.
The optional projection requires vMAR.MLP. The project's tools and
`.providers` lock identify the document source providers from public
repositories. Check the local provider setup before building.

```sh
cmake -S . -B build-vision \
  -DCMAKE_C_COMPILER=clang \
  -DCMAKE_BUILD_TYPE=Release \
  -DVMAR_LV_WITH_LEXICO=ON \
  -DVMAR_LV_BUILD_DOCUMENT_BUNDLE=ON
cmake --build build-vision --parallel
ctest --test-dir build-vision --output-on-failure
```

If packages are not found, pass the installed prefix with
`-DCMAKE_PREFIX_PATH=/path/to/prefix`. The experimental
`-DVMAR_LV_WITH_MLP=ON` option requires the vMAR.MLP CMake package.

## Installed C23 consumer

```sh
cmake --install build-vision --prefix "$HOME/.local/vmar-vision"
sh scripts/validate_install.sh build-vision
```

```cmake
find_package(vmar_lss_vision 0.1 CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE vmar_lss_vision::document)
```

```c
#include <vmar_lss_vision/semantic.h>

int main(int argc, char **argv) {
    if (argc != 2) return 2; /* vMAR.LSS.ES resources/es path */
    vmar_lv_document_engine *engine = NULL;
    vmar_lss_document *doc = NULL;
    if (vmar_lv_document_open(argv[1], &engine) != VMAR_LV_OK) return 1;
    vmar_lv_status status = vmar_lv_document_semantic(
        engine, "example", "El sistema mejoraba el agua.", &doc);
    vmar_lss_document_free(doc);
    vmar_lv_document_close(engine);
    return status == VMAR_LV_OK ? 0 : 1;
}
```

This API analyzes transcribed text. For pixel input, see
`vmar_lss_vision/auto_line.h` and `vmar_lss_vision/touching.h`. An installed
consumer example is available in `examples/installed_consumer/`.

## Experiments and validation

```sh
python3 scripts/validate_release.py --build build-vision
python3 scripts/release_manifest.py --verify
```

The release audit checks the Release build, installation and external consumer,
plus a separate ASan/UBSan build. R oracles are in `reference/R/`. The PGM
experimental route and dataset format are described in the
[experiment guide](docs/EXPERIMENTO_PGM.md).

Local development used synthetic cases and contract tests. Accuracy on
independent real documents and unseen fonts remains to be evaluated.
Hashes check integrity and do not establish authenticity. See
[RELEASE_ID.json](RELEASE_ID.json) for the candidate version.

## Repository layout

- `include/vmar_lss_vision/` and `src/` — C23 API and implementation.
- `tests/`, `test_*.c` and `reference/R/` — contract tests and independent references.
- `examples/` — installed API consumers.
- `tools/` and `scripts/` — experiments, audit and distribution.
- `docs/` — scope, protocols and local acceptance records.

The project lock identifies source providers. Offline reconstruction also
requires verified snapshots and installed Image and Prototypes packages.
