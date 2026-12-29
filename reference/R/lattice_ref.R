comparar_lattice <- function(ejecutable="build-vision/test_lattice",
                              archivo_recursos="build-vision/lex_resources.txt") {
  recursos <- readLines(archivo_recursos,warn=FALSE)[1]
  tabla <- read.csv(file.path(recursos,"01_lexico_es_general_dsneuralrnas.csv"),
                    fileEncoding="UTF-8",stringsAsFactors=FALSE)
  opciones <- expand.grid(c("a"),c("g"),c("u"),c("x","a"),
                          stringsAsFactors=FALSE)
  palabras <- apply(opciones,1,paste0,collapse="")
  visual <- c(0,.5-.1)
  costo <- visual+ifelse(palabras %in% tabla$palabra,0,1)
  elegido <- which.min(costo)
  ref <- c(palabras[1],palabras[elegido])
  salida <- system2(normalizePath(ejecutable,mustWork=TRUE),
                    args=c(shQuote(recursos),"--csv"),stdout=TRUE)
  stopifnot(is.null(attr(salida,"status")) || attr(salida,"status")==0L)
  v <- strsplit(salida,",",fixed=TRUE)[[1]]
  stopifnot(length(v)==5L,identical(v[1:2],ref),
            abs(as.numeric(v[3])-visual[elegido])<1e-12,
            as.integer(v[4])==2L,as.integer(v[5])==0L)
  cat("PASS H05b lattice C-R\n")
  invisible(v)
}
