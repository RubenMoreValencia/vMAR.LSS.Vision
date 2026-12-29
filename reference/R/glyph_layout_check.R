# Annotated fixture, coordinates in zero-based pixels.
comparar_glifos <- function(ejecutable="build-vision/test_glyph_layout") {
  esperado <- rbind(c(1,0,2,4,5,1),c(7,1,2,4,6,1))
  salida <- system2(normalizePath(ejecutable,mustWork=TRUE),
                    args="--csv",stdout=TRUE)
  stopifnot(is.null(attr(salida,"status")) || attr(salida,"status")==0L)
  obtenido <- as.matrix(read.csv(text=paste(salida,collapse="\n"),header=FALSE))
  stopifnot(identical(dim(obtenido),dim(esperado)),all(obtenido==esperado))
  colnames(obtenido) <- c("x","y","width","height","ink_pixels","attached_marks")
  print(obtenido)
  cat("PASS H02.3 glifos C-R\n")
  invisible(obtenido)
}
