sauvola_ref <- function(im, ventana=3L, k=0.2, R=128) {
  stopifnot(is.matrix(im), ventana>=3, ventana<=255,
            ventana%%2==1, is.finite(k), k>=0, k<=1,
            is.finite(R), R>0)
  h <- nrow(im); w <- ncol(im); r <- ventana%/%2
  salida <- matrix(0L,h,w)
  for(y in seq_len(h)) for(x in seq_len(w)) {
    zona <- im[max(1,y-r):min(h,y+r),max(1,x-r):min(w,x+r),drop=FALSE]
    media <- mean(zona)
    desv <- sqrt(max(0,mean(zona^2)-media^2))
    umbral <- media*(1+k*(desv/R-1))
    salida[y,x] <- as.integer(im[y,x]<=umbral)
  }
  salida
}
comparar_sauvola <- function(ejecutable="build-vision/test_sauvola") {
  im <- matrix(c(
    245,245,240,245,245,
    245,20,25,240,245,
    240,22,30,235,240,
    245,240,235,18,245,
    250,245,240,245,250
  ),5,5,byrow=TRUE)
  ref <- sauvola_ref(im)
  salida <- system2(normalizePath(ejecutable,mustWork=TRUE),
                    args="--csv",stdout=TRUE)
  stopifnot(is.null(attr(salida,"status")) || attr(salida,"status")==0L)
  obtenido <- as.matrix(read.csv(text=paste(salida,collapse="\n"),header=FALSE))
  stopifnot(identical(dim(obtenido),dim(ref)),all(obtenido==ref))
  print(ref)
  cat("PASS H02.2 Sauvola C-R\n")
  invisible(ref)
}
