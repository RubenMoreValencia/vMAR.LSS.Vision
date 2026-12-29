# Distribución H08a

El destino CMake vmar_lss_vision::document instala un archivo estático con
el adaptador documental y las fuentes fijadas de LSS, ES, Lexico y PLN.
La biblioteca base vision conserva sus dependencias de vMAR.Image y
vMAR.Prototypes instaladas. El consumidor necesita sus paquetes CMake.

El directorio de recursos ES se proporciona explícitamente en ejecución.
Los recursos y modelos deben conservar sus licencias y sus hashes.
La instalación de cabeceras no garantiza conformidad con un esquema JSON.

El consumidor externo se compila en un directorio temporal a partir de una
copia del ejemplo y enlaza los destinos instalados. La prueba usa los
recursos del snapshot activo para abrir el motor documental.

H07 conserva pendiente la evaluación con un banco real independiente.
Esta preparación de distribución no constituye aceptación científica.
