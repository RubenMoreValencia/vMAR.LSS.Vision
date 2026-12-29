bootstrap_pareado_ref <- function(docs,replicas=1000L,semilla=12345) {
    n <- nrow(docs)
    estado <- as.numeric(semilla)
    rango <- 2147483646
    limite <- rango-rango%%n
    sortear <- function() {
        repeat {
            estado <<- (estado*16807)%%2147483647
            x <- estado-1
            if (x<limite) return(as.integer(x%%n)+1L)
        }
    }
    cer <- wer <- rep(NA_real_,replicas)
    for (b in seq_len(replicas)) {
        ids <- vapply(seq_len(n),function(i) sortear(),integer(1))
        d <- docs[ids,,drop=FALSE]
        if (sum(d$cr)>0) cer[b] <- (sum(d$vc)-sum(d$lc))/sum(d$cr)
        if (sum(d$wr)>0) wer[b] <- (sum(d$vw)-sum(d$lw))/sum(d$wr)
    }
    resumir <- function(x,delta) {
        x <- sort(x[is.finite(x)])
        if (!length(x)) return(c(delta,NA_real_,NA_real_,0))
        c(delta,x[ceiling(.025*length(x))],x[ceiling(.975*length(x))],length(x))
    }
    dc <- if(sum(docs$cr)>0) (sum(docs$vc)-sum(docs$lc))/sum(docs$cr) else NA_real_
    dw <- if(sum(docs$wr)>0) (sum(docs$vw)-sum(docs$lw))/sum(docs$wr) else NA_real_
    c(resumir(cer,dc),resumir(wer,dw))
}
comparar_bootstrap <- function(ejecutable="build-vision/test_bootstrap") {
    docs <- data.frame(vc=c(1,4,0),cr=c(14,7,4),vw=c(1,2,0),wr=c(3,2,1),
                       lc=c(0,3,1),lw=c(0,1,1))
    esperado <- bootstrap_pareado_ref(docs)
    salida <- system2(normalizePath(ejecutable,mustWork=TRUE),args="--csv",stdout=TRUE)
    stopifnot(is.null(attr(salida,"status")) || attr(salida,"status")==0L)
    obtenido <- as.numeric(strsplit(salida,",",fixed=TRUE)[[1]])
    stopifnot(length(obtenido)==8L,all(abs(obtenido-esperado)<1e-12))
    cat("PASS H07f bootstrap C-R\n")
    invisible(setNames(obtenido,c("delta_CER","CER_inf","CER_sup","CER_validas",
                                   "delta_WER","WER_inf","WER_sup","WER_validas")))
}
