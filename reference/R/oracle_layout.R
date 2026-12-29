segmentar_ref <-
function(
        mascara,
        salto_fila = 1L,
        espacio_palabra = 3L
) {
    stopifnot(
        is.matrix(mascara),
        salto_fila >= 0L,
        espacio_palabra >= 1L
    )
    
    filas <- which(rowSums(mascara) > 0)
    
    if (!length(filas)) return(NULL)
    
    grupos <- split(
        filas,
        cumsum(c(TRUE, diff(filas) > salto_fila + 1L))
    )
    
    cajas <- list()
    
    for (i in seq_along(grupos)) {
        ff <- grupos[[i]]
        
        banda <- mascara[
            min(ff):max(ff), , drop = FALSE
        ]
        
        columnas <- which(colSums(banda) > 0)
        
        palabras <- split(
            columnas,
            cumsum(c(TRUE, diff(columnas) > espacio_palabra))
        )
        
        for (j in seq_along(palabras)) {
            cc <- palabras[[j]]
            
            sub <- banda[
                , min(cc):max(cc), drop = FALSE
            ]
            
            rr <- which(rowSums(sub) > 0) + min(ff) - 1L
            
            cajas[[length(cajas) + 1L]] <- c(
                x = min(cc) - 1L,
                y = min(rr) - 1L,
                width = max(cc) - min(cc) + 1L,
                height = max(rr) - min(rr) + 1L,
                line_id = i - 1L,
                word_id = j - 1L
            )
        }
    }
    
    do.call(rbind, cajas)
}
