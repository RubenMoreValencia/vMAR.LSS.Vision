split_ref <- function(im,min_width=2L,max_density=0.7) {
  stopifnot(is.matrix(im),min_width>=1,max_density>=0,max_density<=1)
  col <- colSums(im!=0)
  w <- length(col)
  if(w<2*min_width || max(col)==0) return(NULL)
  cuts <- seq.int(min_width,w-min_width)
  rows <- list()
  for(cut in cuts) {
    left <- sum(col[seq_len(cut)])
    right <- sum(col[seq.int(cut+1,w)])
    density <- (col[cut]+col[cut+1])/(2*max(col))
    if(left>0 && right>0 && density<=max_density)
      rows[[length(rows)+1L]] <- c(cut,left,right,density)
  }
  if(!length(rows)) return(NULL)
  out <- do.call(rbind,rows)
  out[order(out[,4],out[,1]),,drop=FALSE]
}
comparar_split <- function(ejecutable="build-vision/test_split") {
  im <- matrix(c(
    1,1,0,0,1,1,
    1,1,1,1,1,1,
    1,1,0,0,1,1,
    1,1,0,0,1,1
  ),4,6,byrow=TRUE)
  ref <- split_ref(im)
  salida <- system2(normalizePath(ejecutable,mustWork=TRUE),
                    args="--csv",stdout=TRUE)
  stopifnot(is.null(attr(salida,"status")) || attr(salida,"status")==0L)
  obtenido <- as.matrix(read.csv(text=paste(salida,collapse="\n"),header=FALSE))
  stopifnot(identical(dim(obtenido),dim(ref)),
            isTRUE(all.equal(unname(obtenido),unname(ref),tolerance=1e-12)))
  colnames(obtenido) <- c("cut","left_ink","right_ink","density")
  print(obtenido)
  cat("PASS H02.4 split C-R\n")
  invisible(obtenido)
}
