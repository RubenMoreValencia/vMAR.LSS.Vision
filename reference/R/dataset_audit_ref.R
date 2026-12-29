comparar_auditoria_banco <- function(python="python3") {
    carpeta <- tempfile("vision-banco-")
    dir.create(carpeta)
    on.exit(unlink(carpeta,recursive=TRUE),add=TRUE)
    estado <- system2(python,c(shQuote("tools/make_audit_fixture.py"),shQuote(carpeta)))
    stopifnot(estado==0L)
    archivo <- file.path(carpeta,"manifest.tsv")
    datos <- read.delim(archivo,sep="\t",colClasses="character",quote="",comment.char="")
    salida <- system2(python,c(shQuote("tools/audit_dataset.py"),shQuote(archivo),
                               "--resumen-tsv"),stdout=TRUE)
    stopifnot(is.null(attr(salida,"status")) || attr(salida,"status")==0L)
    r <- read.delim(text=paste(salida,collapse="\n"),sep="\t")
    esperado <- c(nrow(datos),length(unique(datos$documento)),length(unique(datos$sha256)),
                  sum(datos$particion=="train"),sum(datos$particion=="calibration"),
                  sum(datos$particion=="test"))
    stopifnot(nrow(r)==1L,identical(as.integer(unlist(r[1,],use.names=FALSE)),
                                    as.integer(esperado)))
    cat("PASS H07g auditoria banco Python-R\n")
    invisible(r)
}
