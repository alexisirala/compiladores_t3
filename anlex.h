#ifndef ANLEX_H
#define ANLEX_H

#include <stdio.h>

// Definiciones de tokens
typedef enum {
    L_CORCHETE,   // [
    R_CORCHETE,   // ]
    L_LLAVE,      // {
    R_LLAVE,      // }
    COMA,         // ,
    DOS_PUNTOS,   // :
    STRING,       // "..."
    NUMBER,       // 123, 45.6, 1e10, etc.
    PR_TRUE,      // true, TRUE
    PR_FALSE,     // false, FALSE
    PR_NULL,      // null, NULL
    ERR_LEX,      // error léxico
    EOF_TOKEN     // fin de archivo
} TokenType;

typedef struct {
    TokenType type;
    char value[256];  // Para guardar el valor del token (strings, números)
    int line;
    int column;     
} Token;

// Prototipo de las funciones
void analizar_linea(const char *linea, FILE *fout, int nro_linea);
void imprimir_token(TokenType tipo, FILE *fout);
const char* token_to_string(TokenType tipo);

#endif