comparar_proyeccion <- function(ejecutable="build-vision/test_projection") {
  salida <- system2(normalizePath(ejecutable,mustWork=TRUE),
                    args="--csv",stdout=TRUE)
  stopifnot(is.null(attr(salida,"status")) || attr(salida,"status")==0L)
  v <- as.numeric(strsplit(salida,",",fixed=TRUE)[[1]])
  stopifnot(length(v)==66L,all(is.finite(v)),v[2]<v[1])
  pred <- matrix(v[3:66],nrow=4,byrow=TRUE)
  target <- matrix(0,4,16)
  target[1:2,1] <- 1
  target[3:4,2] <- 1
  mse <- mean((pred-target)^2)
  stopifnot(abs(mse-v[2])<1e-10)
  cat("PASS H04-M perdida C-R\n")
  invisible(c(inicial=v[1],final=v[2],mse_R=mse))
}
