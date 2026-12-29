otsu_ref <- function(x) {
  stopifnot(is.matrix(x), length(x)>0, all(x>=0 & x<=255), all(x==floor(x)))
  h <- tabulate(as.integer(x)+1L, nbins=256L)
  z <- 0:255
  score <- rep(-Inf,255)
  for (t in 0:254) {
    a <- z<=t
    w <- sum(h[a]); n <- sum(h)
    if (w>0 && w<n) {
      d <- sum(z[a]*h[a])/w - sum(z[!a]*h[!a])/(n-w)
      score[t+1L] <- (w/n)*((n-w)/n)*d*d
    }
  }
  if(all(!is.finite(score))) return(NA_integer_)
  which.max(score)-1L
}
stopifnot(otsu_ref(matrix(c(10,10,240,240),nrow=2))==10L)
stopifnot(is.na(otsu_ref(matrix(42,2,2))))
cat("PASS oracle R Otsu\n")
