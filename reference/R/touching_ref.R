comparar_glifos_unidos <- function(ejecutable="build-vision/test_touching",
                                  archivo_recursos="build-vision/lex_resources.txt") {
    recursos <- readLines(archivo_recursos,warn=FALSE)[1]
    salida <- system2(normalizePath(ejecutable,mustWork=TRUE),
                      args=c(shQuote(recursos),"--csv"),stdout=TRUE)
    stopifnot(is.null(attr(salida,"status")) || attr(salida,"status")==0L)
    v <- as.numeric(strsplit(salida,",",fixed=TRUE)[[1]])
    mascara <- matrix(1L,nrow=12,ncol=8)
    mascara[,3:6] <- 0L
    mascara[7,] <- 1L
    columnas <- colSums(mascara)
    densidad <- (columnas[v[2]]+columnas[v[2]+1L])/(2*max(columnas))
    stopifnot(length(v)==5L,all(is.finite(v)),v[1]==1,v[2]>=2,v[2]<=6,
              v[3]>v[4],abs(v[5]-densidad)<1e-12)
    cat("PASS H07c glifos unidos C-R\n")
    invisible(v)
}
