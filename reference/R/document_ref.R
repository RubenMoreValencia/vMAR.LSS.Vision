comparar_documento <- function(ejecutable="build-vision/test_document",
                                archivo_recursos="build-vision/lex_resources.txt") {
    recursos <- readLines(archivo_recursos, warn=FALSE)[1]
    texto <- "El agua produce energia."
    # Referencia independiente para los límites ASCII de esta muestra.
    palabras <- gregexpr("[A-Za-z]+", texto, perl=TRUE)[[1]]
    inicio <- as.integer(palabras)-1L
    fin <- inicio+attr(palabras,"match.length")
    stopifnot(identical(inicio,c(0L,3L,8L,16L)),
              identical(as.integer(fin),c(2L,7L,15L,23L)))
    salida <- system2(normalizePath(ejecutable,mustWork=TRUE),
                      args=c(shQuote(recursos),"--csv"),stdout=TRUE)
    stopifnot(is.null(attr(salida,"status")) || attr(salida,"status")==0L)
    valores <- as.integer(strsplit(salida,",",fixed=TRUE)[[1]])
    stopifnot(length(valores)==3L, !anyNA(valores),
              valores[1]==length(inicio), valores[2]>0L, valores[3]==0L)
    cat("PASS H06a documento C-R\n")
    invisible(setNames(valores,c("tokens","dependencias_candidatas","relaciones")))
}
