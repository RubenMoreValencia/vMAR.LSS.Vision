# Ejecución experimental H07h

La ruta experimental utiliza centroides globales, Natural64 y el decodificador
léxico H05b. Se ejecuta sobre líneas horizontales en PGM P2/P5 de 8 bits
(hasta 16 millones de píxeles). El modelo se ajusta de nuevo por línea.
No se aplica la separación H07c en esta ruta de referencia.

Preparar un manifiesto H07g con documentos y particiones. Preparar además
un TSV UTF-8 con encabezado documento, imagen, sha256, unicode separados
por tabuladores. Cada fila identifica un recorte de glifo etiquetado de
entrenamiento. Unicode es el entero decimal del escalar. Las rutas son
relativas al manifiesto de glifos y el documento debe pertenecer a train.

Desde la raíz, sustituir las rutas de ejemplo por las del banco autorizado.

    python3 tools/run_experiment.py \
      --manifest /ruta/banco/manifest.tsv \
      --glyphs /ruta/banco/glyphs.tsv \
      --executable build-vision/recognize_pgm \
      --resources "$(cat build-vision/lex_resources.txt)" \
      --output /ruta/resultados/ensayo01

La salida nueva contiene predicciones.tsv para evaluate_ablation y
provenance.json con hashes, parámetros y diagnósticos. Un error de lectura
o entrenamiento detiene el ensayo. Un rechazo de reconocimiento se registra
como abstención con hipótesis vacías. Revisar los diagnósticos antes de
interpretar las métricas. No reutilizar la carpeta de salida.

La prueba incluida genera formas geométricas sintéticas y comprueba el flujo
de ejecución. No mide precisión en documentos reales. Se requiere revisar
origen, licencias, anotaciones y separación documental de recortes, y evaluar
fuentes no vistas antes de aceptar resultados científicos.
