comparar_visual <- function(ejecutable="build-vision/test_visual") {
  # Independent check of Euclidean distance and margin from the exported features.
  salida <- system2(normalizePath(ejecutable,mustWork=TRUE),
                    args="--csv",stdout=TRUE)
  stopifnot(is.null(attr(salida,"status")) || attr(salida,"status")==0L)
  v <- as.numeric(strsplit(salida,",",fixed=TRUE)[[1]])
  stopifnot(length(v)==132L,all(is.finite(v)),v[129]==65,
            abs(v[130])<1e-12,v[131]>0)
  a <- v[1:64]; b <- v[65:128]
  d1 <- sqrt(sum((a-a)^2)); d2 <- sqrt(sum((a-b)^2))
  stopifnot(abs(d1-v[130])<1e-12,abs(d2-v[131])<1e-10)
  margen <- (d2-d1)/d2
  stopifnot(abs(margen-v[132])<1e-12)
  cat("PASS H04a visual C-R\n")
  invisible(v)
}
