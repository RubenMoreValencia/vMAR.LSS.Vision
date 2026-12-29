comparar_lexico <- function(ejecutable="build-vision/test_lexical",
                             archivo_recursos="build-vision/lex_resources.txt") {
  recursos <- readLines(archivo_recursos,warn=FALSE)[1]
  tabla <- read.csv(file.path(recursos,"01_lexico_es_general_dsneuralrnas.csv"),
                    fileEncoding="UTF-8",stringsAsFactors=FALSE)
  palabras <- c("zzzzzz","agua")
  conocido <- palabras %in% tabla$palabra
  stopifnot(identical(conocido,c(FALSE,TRUE)))
  costos <- c(0,.4)+ifelse(conocido,0,1)
  elegido <- if(min(costos)<costos[1]-.1) which.min(costos) else 1L
  ref <- c(0,elegido-1,0,costos[elegido],as.integer(elegido!=1))
  salida <- system2(normalizePath(ejecutable,mustWork=TRUE),
    args=c(shQuote(recursos),"--csv"),stdout=TRUE)
  stopifnot(is.null(attr(salida,"status")) || attr(salida,"status")==0L)
  obtenido <- as.numeric(strsplit(salida,",",fixed=TRUE)[[1]])
  stopifnot(length(obtenido)==5L,isTRUE(all.equal(obtenido,ref,tolerance=1e-12)))
  cat("PASS H05a lexico C-R\n")
  invisible(obtenido)
}
