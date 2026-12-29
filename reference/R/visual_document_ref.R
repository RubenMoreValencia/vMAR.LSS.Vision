comparar_documento_visual <- function(ejecutable="build-vision/test_visual_document",
                                      archivo_recursos="build-vision/lex_resources.txt") {
    recursos <- readLines(archivo_recursos,warn=FALSE)[1]
    salida <- system2(normalizePath(ejecutable,mustWork=TRUE),
                      args=c(shQuote(recursos),"--csv"),stdout=TRUE)
    stopifnot(is.null(attr(salida,"status")) || attr(salida,"status")==0L)
    v <- strsplit(salida,",",fixed=TRUE)[[1]]
    palabras <- c("El","sistema","mejoraba","el","agua")
    texto <- paste(palabras,collapse=" ")
    inicio <- nchar(paste(palabras[-5],collapse=" "),type="bytes")+1L
    fin <- inicio+nchar(palabras[5],type="bytes")
    stopifnot(length(v)==6L,v[1]=="agux",v[2]==palabras[5],
              as.integer(v[3])==inicio,as.integer(v[4])==fin,
              substr(texto,inicio+1L,fin)=="agua",
              as.integer(v[5])==1L,as.integer(v[6])==nchar(texto,type="bytes"))
    cat("PASS H06c documento visual C-R\n")
    invisible(v)
}
