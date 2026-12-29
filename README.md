# vMAR.LSS.Vision
Candidato inicial H01: API C23 de vistas grises, Otsu, máscara y margen. No implementa aún OCR completo ni integra proveedores vMAR.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
Rscript reference/R/compare.R build/vision_probe
cmake --install build --prefix "$PWD/stage"
cmake -S examples/consumer -B build-consumer -DCMAKE_PREFIX_PATH="$PWD/stage"
cmake --build build-consumer
./build-consumer/vision_demo
```
El contraste R requiere ejecutar desde la raíz. Los scripts de referencia usan R base.
