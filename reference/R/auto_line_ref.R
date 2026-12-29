comparar_linea_automatica <- function(ejecutable="build-vision/test_auto_line",
                                     archivo_recursos="build-vision/lex_resources.txt") {
    recursos <- readLines(archivo_recursos,warn=FALSE)[1]
    salida <- system2(normalizePath(ejecutable,mustWork=TRUE),
                      args=c(shQuote(recursos),"--csv"),stdout=TRUE)
    stopifnot(is.null(attr(salida,"status")) || attr(salida,"status")==0L)
    v <- strsplit(salida,",",fixed=TRUE)[[1]]
    x <- c(1L,10L,25L,41L)
    ancho <- c(2L,12L,12L,2L)
    espacios <- pmax(0L,x[-1]-(x[-length(x)]+ancho[-length(ancho)]))
    palabras <- 1L+sum(espacios>=8L)
    stopifnot(length(v)==6L,v[1]=="agua",as.integer(v[2])==length(x),
              as.integer(v[3])==palabras,identical(as.integer(v[4:6]),x[1:3]))
    cat("PASS H07b linea automatica C-R\n")
    invisible(v)
}
