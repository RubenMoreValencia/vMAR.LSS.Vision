# Auditoría del banco experimental

El manifiesto UTF-8 TSV contiene las columnas documento, particion, estrato,
imagen, sha256, referencia y licencia. Las particiones permitidas son train,
calibration y test. El identificador documento debe identificar el documento
de origen, incluso cuando se extraigan varias líneas o recortes.

Ejecutar desde la raíz del proyecto

    python3 tools/audit_dataset.py /ruta/banco/manifest.tsv

El auditor verifica presencia, rutas dentro del banco, SHA-256 y separación
por identificador de documento y por bytes idénticos. No detecta recortes
similares, duplicados transformados ni identificadores de origen incorrectos.
La licencia registrada requiere revisión humana. No se verifica el contenido
semántico de las transcripciones.

El generador make_audit_fixture.py crea únicamente una muestra sintética
para probar el auditor. La presencia de particiones vacías se informa en
el resumen. La aceptación experimental requiere un banco real autorizado,
suficiente para los estratos declarados, con particiones congeladas antes
de entrenar y calibrar. Conservar manifiesto, modelo, recursos y resultados.
