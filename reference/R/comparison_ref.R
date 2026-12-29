comparar_modelos <- function(ejecutable="build-vision/test_comparison") {
  salida <- system2(normalizePath(ejecutable,mustWork=TRUE),args="--csv",stdout=TRUE)
  stopifnot(is.null(attr(salida,"status")) || attr(salida,"status")==0L)
  res <- as.integer(strsplit(salida,",",fixed=TRUE)[[1]])
  stopifnot(length(res)==7L,all(!is.na(res)),res[1]==sum(res[4:7]),
            res[2]==res[4]+res[5],res[3]==res[4]+res[6])
  # Independent baseline on the same synthetic fixture.
  train <- c(.1,.2,.8,.9)
  test <- c(.15,.85)
  centers <- c(mean(train[1:2]),mean(train[3:4]))
  pred <- vapply(test,function(x) which.min(abs(x-centers)),integer(1))
  stopifnot(sum(pred==c(1L,2L))==res[2])
  names(res) <- c("n","base","mlp","ambos","solo_base","solo_mlp","ninguno")
  print(res)
  cat("PASS H04-M comparacion C-R\n")
  invisible(res)
}
