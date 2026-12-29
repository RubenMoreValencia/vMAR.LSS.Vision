# H08c Preparación de publicación local

La carpeta preparada contiene los archivos del manifiesto SHA256SUMS.
Se incluyen fuentes, cabeceras, ejemplos, pruebas, documentación, herramientas
y el lock del snapshot. Se excluyen los árboles de compilación, .git, cachés
y los snapshots de proveedores. Conservar los snapshots verificados por
separado si se requiere compilación sin conexión.

Antes de preparar la carpeta, ejecutar la auditoría H08b, generar RELEASE_ID
y SHA256SUMS con el expediente aprobado. Cada cambio posterior exige
regenerar el manifiesto. Si cambian fuentes de ejecución o proveedores,
repetir la auditoría antes de generar el expediente final.

La carpeta de destino debe ser nueva y estar fuera del proyecto.
El preparador verifica los hashes antes y después de copiar. El propietario
revisa la carpeta y realiza manualmente la publicación en GitHub Desktop.

El estado local-candidate registra aceptación técnica local. La evaluación
científica con documentos reales independientes sigue pendiente. No se
promueve automáticamente a versión estable.
