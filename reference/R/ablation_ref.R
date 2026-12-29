comparar_ablacion <- function(ejecutable="build-vision/evaluate_ablation",
                            archivo="tests/data/ablation_fixture.tsv") {
    # Requiere las funciones independientes de H07d.
    source("reference/R/evaluation_ref.R",local=TRUE,encoding="UTF-8")
    datos <- read.delim(archivo,sep="\t",quote="",comment.char="",
                        colClasses="character",na.strings=NULL,
                        check.names=FALSE,strip.white=FALSE,encoding="UTF-8")
    salida <- system2(normalizePath(ejecutable,mustWork=TRUE),
                      args=shQuote(normalizePath(archivo,mustWork=TRUE)),stdout=TRUE)
    stopifnot(is.null(attr(salida,"status")) || attr(salida,"status")==0L)
    observado <- read.delim(text=paste(salida,collapse="\n"),sep="\t",
                            quote="",comment.char="",check.names=FALSE)
    stopifnot(nrow(observado)==nrow(datos),
              identical(as.character(observado$documento),datos$documento),
              identical(as.character(observado$estrato),datos$estrato),
              all(observado$aceptado==as.integer(datos$aceptado)))
    for (i in seq_len(nrow(datos))) {
        v <- evaluar_texto_ref(datos$referencia[i],datos$visual[i])
        l <- evaluar_texto_ref(datos$referencia[i],datos$lexico[i])
        esperado <- c(v[1:4],l[1],l[3])
        obtenido <- as.numeric(unlist(observado[i,c("vc","cr","vw","wr","lc","lw")],use.names=FALSE))
        stopifnot(all(obtenido==esperado))
    }
    resumen <- function(idx,etiqueta) {
        d <- observado[idx,,drop=FALSE]
        dividir <- function(a,b) if(b>0) a/b else NA_real_
        data.frame(estrato=etiqueta,registros=nrow(d),
                   documentos=length(unique(d$documento)),
                   cobertura=mean(d$aceptado==1L),
                   cer_visual=dividir(sum(d$vc),sum(d$cr)),
                   cer_lexico=dividir(sum(d$lc),sum(d$cr)),
                   wer_visual=dividir(sum(d$vw),sum(d$wr)),
                   wer_lexico=dividir(sum(d$lw),sum(d$wr)))
    }
    grupos <- split(seq_len(nrow(observado)),observado$estrato)
    tabla <- do.call(rbind,c(list(resumen(seq_len(nrow(observado)),"TOTAL")),
                            lapply(names(grupos),function(g) resumen(grupos[[g]],g))))
    rownames(tabla) <- NULL
    cat("PASS H07e ablacion C-R\n")
    invisible(tabla)
}
