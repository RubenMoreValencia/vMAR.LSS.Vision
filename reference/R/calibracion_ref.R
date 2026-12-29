comparar_calibracion <- function(ejecutable="build-vision/test_calibrated") {
  train <- c(0,2,10,12)
  cal <- c(.5,1.5,10.5,11.5)
  mu <- c(mean(train[1:2]),mean(train[3:4]))
  prob <- t(vapply(cal,function(x) {
    z <- -abs(x-mu)
    e <- exp(z-max(z))
    e/sum(e)
  },numeric(2)))
  best <- apply(prob,1,max)
  margin <- apply(prob,1,function(x) abs(diff(x)))
  q7 <- function(x,p) unname(quantile(x,p,type=7))
  ref <- c(q7(best,.05),q7(margin,.05),
           q7(abs(train[1:2]-mu[1]),.95),q7(abs(train[3:4]-mu[2]),.95))
  salida <- system2(normalizePath(ejecutable,mustWork=TRUE),args="--csv",stdout=TRUE)
  stopifnot(is.null(attr(salida,"status")) || attr(salida,"status")==0L)
  obtenido <- as.numeric(strsplit(salida,",",fixed=TRUE)[[1]])
  stopifnot(length(obtenido)==4L,isTRUE(all.equal(obtenido,ref,tolerance=1e-10)))
  print(ref)
  cat("PASS H04b calibracion C-R\n")
  invisible(ref)
}
