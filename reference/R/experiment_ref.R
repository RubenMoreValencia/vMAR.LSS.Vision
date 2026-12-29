comparar_experimento <- function(ejecutable="build-vision/recognize_pgm",
                                 archivo_recursos="build-vision/lex_resources.txt",
                                 python="python3") {
    recursos <- readLines(archivo_recursos,warn=FALSE)[1]
    raiz <- tempfile("vision-experimento-")
    on.exit(unlink(raiz,recursive=TRUE),add=TRUE)
    estado <- system2(python,c(shQuote("tests/test_experiment.py"),
        shQuote(normalizePath(ejecutable,mustWork=TRUE)),shQuote(recursos),
        shQuote(normalizePath("tools/run_experiment.py",mustWork=TRUE)),shQuote(raiz)))
    stopifnot(estado==0L)
    d <- read.delim(file.path(raiz,"predicciones.tsv"),sep="\t",
                    colClasses="character",quote="",comment.char="")
    source("reference/R/evaluation_ref.R",local=TRUE,encoding="UTF-8")
    visual <- evaluar_texto_ref(d$referencia[1],d$visual[1])
    lexico <- evaluar_texto_ref(d$referencia[1],d$lexico[1])
    stopifnot(nrow(d)==1L,d$aceptado[1]=="1",d$visual[1]=="agua",
              d$lexico[1]=="agua",visual[1]==0,lexico[1]==0,
              file.exists(file.path(raiz,"provenance.json")))
    cat("PASS H07h experimento C-Python-R\n")
    invisible(d)
}
