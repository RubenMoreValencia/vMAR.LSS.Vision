# Protocolo de ablación H07e

El archivo TSV de prueba contiene ejemplos textuales sintéticos preparados
para verificar el evaluador. No representa resultados de OCR ni un banco
independiente. El ejecutable consume predicciones producidas previamente.

## Formato

Una fila por unidad evaluada, con encabezado exacto:
documento, estrato, aceptado, referencia, visual, lexico, separados por tabuladores.
No se admiten tabuladores o saltos de línea dentro de campos. Aceptado vale
1 si existe lectura y 0 si hay abstención. En abstención ambas hipótesis
deben quedar vacías. Conservar las referencias aunque haya abstención.

## Experimento

1. Separar entrenamiento, calibración y prueba por documento de origen.
2. Congelar modelo, recursos, umbrales y política de abstención antes de prueba.
3. Obtener la lectura visual y la lectura con léxico sobre las mismas unidades.
4. Registrar documento, estrato, fuente, licencia, versión del modelo y recursos.
5. Ejecutar evaluate_ablation sobre el TSV y comparar los recuentos con R.
6. Informar CER y WER agrupados por suma de errores y denominadores, cobertura
   por unidad y resultados por estrato. La abstención cuenta como hipótesis
   vacía en las tasas globales. Las tasas sin denominador son indefinidas.
7. Examinar diferencias pareadas por documento y estimar incertidumbre por
   remuestreo de documentos cuando exista un banco suficiente.

El modo visual y el modo léxico deben corresponder al mismo modelo y los
mismos datos de entrada. Registrar también las correcciones que empeoran
la lectura. La evaluación de fuentes nuevas requiere documentos independientes.
