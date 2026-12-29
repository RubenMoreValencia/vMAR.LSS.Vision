# H08b Auditoría local

Desde la raíz, ejecutar python3 scripts/validate_release.py --build build-vision.
Se compila y prueba Release, se instala y ejecuta el consumidor externo,
y se configura un árbol Debug temporal con AddressSanitizer y UBSan.
El recibo se guarda en build-vision/h08b-acceptance.json. Los proveedores
binarios externos pueden no estar instrumentados. La plataforma debe admitir
los sanitizadores. --skip-sanitizers genera un recibo parcial.

Tras revisar el recibo, ejecutar:

    python3 scripts/release_manifest.py --write --version 0.1.0-rc.1 --receipt build-vision/h08b-acceptance.json
    python3 scripts/release_manifest.py --verify

El manifiesto cubre fuentes, cabeceras, ejemplos, pruebas, herramientas,
documentación y el lock del snapshot si existe. Excluye cachés de compilación,
.git, .DS_Store y el propio SHA256SUMS. Los snapshots de proveedores se
reconstruyen con la herramienta de adquisición del proyecto. Para entrega
sin conexión se requiere conservar los snapshots verificados por separado.

El estado local-candidate requiere revisión del propietario antes de publicar.
El recibo técnico no certifica precisión sobre un banco independiente real.
