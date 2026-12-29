distancia_edicion <- function(a,b) {
    if (!length(a)) return(length(b))
    if (!length(b)) return(length(a))
    fila <- seq.int(0L,length(b))
    for (i in seq_along(a)) {
        anterior <- fila
        fila[1] <- i
        for (j in seq_along(b)) {
            fila[j+1L] <- min(anterior[j+1L]+1L,fila[j]+1L,
                              anterior[j]+as.integer(a[i]!=b[j]))
        }
    }
    fila[length(fila)]
}
unidades_palabra <- function(s) {
    s <- sub("^[ \\t\\r\\n\\v\\f]+","",s,perl=TRUE)
    s <- sub("[ \\t\\r\\n\\v\\f]+$","",s,perl=TRUE)
    if (!nzchar(s)) return(character())
    strsplit(s,"[ \\t\\r\\n\\v\\f]+",perl=TRUE)[[1]]
}
evaluar_texto_ref <- function(a,b) {
    ca <- utf8ToInt(enc2utf8(a)); cb <- utf8ToInt(enc2utf8(b))
    wa <- unidades_palabra(a); wb <- unidades_palabra(b)
    c(distancia_edicion(ca,cb),length(ca),distancia_edicion(wa,wb),length(wa))
}
comparar_evaluacion <- function(ejecutable="build-vision/test_evaluation") {
    refs <- c("agua clara","niño","a b","","sol")
    hips <- c("agua rara","nino","a  b","hola","")
    esperado <- t(vapply(seq_along(refs),function(i) evaluar_texto_ref(refs[i],hips[i]),
                         numeric(4)))
    salida <- system2(normalizePath(ejecutable,mustWork=TRUE),args="--csv",stdout=TRUE)
    stopifnot(is.null(attr(salida,"status")) || attr(salida,"status")==0L)
    obtenido <- as.matrix(read.csv(text=paste(salida,collapse="\n"),header=FALSE))
    stopifnot(identical(dim(obtenido),dim(esperado)),all(obtenido==esperado))
    cat("PASS H07d CER WER C-R\n")
    invisible(obtenido)
}
