comparar_pixeles_documento <- function(ejecutable="build-vision/test_pixel_document",
                                       archivo_recursos="build-vision/lex_resources.txt") {
    recursos <- readLines(archivo_recursos,warn=FALSE)[1]
    salida <- system2(normalizePath(ejecutable,mustWork=TRUE),
                      args=c(shQuote(recursos),"--csv"),stdout=TRUE)
    stopifnot(is.null(attr(salida,"status")) || attr(salida,"status")==0L)
    v <- strsplit(salida,",",fixed=TRUE)[[1]]
    esperado <- "agua"
    stopifnot(length(v)==6L,v[1]==esperado,as.integer(v[2])==nchar(esperado),
              identical(as.integer(v[3:6]),utf8ToInt(esperado)))
    cat("PASS H07a pixeles documento C-R\n")
    invisible(v)
}
