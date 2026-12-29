comparar_semantica <- function(ejecutable="build-vision/test_semantic",
                               archivo_recursos="build-vision/lex_resources.txt") {
    recursos <- readLines(archivo_recursos,warn=FALSE)[1]
    salida <- system2(normalizePath(ejecutable,mustWork=TRUE),
                      args=c(shQuote(recursos),"--csv"),stdout=TRUE)
    stopifnot(is.null(attr(salida,"status")) || attr(salida,"status")==0L)
    v <- strsplit(salida,",",fixed=TRUE)[[1]]
    texto <- "El sistema mejoraba el agua."
    evidencia <- substr(texto,as.integer(v[5])+1L,as.integer(v[6]))
    stopifnot(length(v)==6L, v[1]=="1",v[2]=="mejora",
              v[3]=="no_marcada",v[4]=="no_marcada",
              evidencia=="sistema mejoraba el agua")
    cat("PASS H06b semantica C-R\n")
    invisible(v)
}
