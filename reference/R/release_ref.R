verificar_distribucion <- function(manifiesto="SHA256SUMS") {
    stopifnot(file.exists(manifiesto))
    lineas <- readLines(manifiesto,warn=FALSE,encoding="UTF-8")
    stopifnot(length(lineas)>0L,all(grepl("^[0-9a-f]{64}  .+$",lineas)))
    herramienta <- Sys.which("shasum")
    if (!nzchar(herramienta)) stop("Se requiere shasum para esta comprobacion")
    salida <- system2(herramienta,c("-a","256","-c",shQuote(manifiesto)),
                      stdout=TRUE,stderr=TRUE)
    estado <- attr(salida,"status")
    stopifnot(is.null(estado) || estado==0L)
    ok <- sum(grepl(": OK$",salida))
    stopifnot(ok==length(lineas))
    cat("PASS H08b SHA-256 R-shasum\n")
    invisible(data.frame(archivos=length(lineas),verificados=ok))
}
