typo_ref <- function(im,boxes) {
  stopifnot(is.matrix(im),nrow(boxes)>=3)
  widths <- boxes[,3]
  aspect <- terminal <- occupancy <- numeric(nrow(boxes))
  for(i in seq_len(nrow(boxes))) {
    x <- boxes[i,1]; y <- boxes[i,2]
    w <- boxes[i,3]; h <- boxes[i,4]
    crop <- im[seq.int(y+1,y+h),seq.int(x+1,x+w),drop=FALSE]!=0
    spans <- apply(crop,1,function(row) {
      a <- which(row)
      if(length(a)) max(a)-min(a)+1 else 0
    })
    q <- h%/%4
    ends <- if(q) c(seq_len(q),seq.int(h-q+1,h)) else integer(0)
    mids <- setdiff(seq_len(h),ends)
    stopifnot(sum(crop)>0,mean(spans[mids])>0)
    aspect[i] <- w/h
    terminal[i] <- if(length(ends)) mean(spans[ends])/mean(spans[mids]) else 1
    occupancy[i] <- mean(crop)
  }
  c(mean(aspect),sqrt(mean((widths-mean(widths))^2))/mean(widths),
    mean(terminal),mean(occupancy))
}
comparar_tipografia <- function(ejecutable="build-vision/test_typography") {
  im <- matrix(0L,4,11)
  for(x in c(0,4,8)) {
    im[c(1,4),x+1:3] <- 1L
    im[c(2,3),x+2] <- 1L
  }
  cajas <- cbind(c(0,4,8),0,3,4)
  ref <- typo_ref(im,cajas)
  salida <- system2(normalizePath(ejecutable,mustWork=TRUE),
                    args="--csv",stdout=TRUE)
  stopifnot(is.null(attr(salida,"status")) || attr(salida,"status")==0L)
  c <- as.numeric(strsplit(salida,",",fixed=TRUE)[[1]])
  stopifnot(isTRUE(all.equal(c,ref,tolerance=1e-12)))
  print(ref)
  cat("PASS H03 tipografia C-R\n")
  invisible(ref)
}
